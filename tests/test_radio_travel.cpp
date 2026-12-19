// Exercise the real catalog worker and Journal reader without a live station.
#include "features/radio/audio.h"
#include "features/radio/player.h"
#include <windows.h>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace fs = std::filesystem;
using namespace std::chrono_literals;
#define CHECK(c) do { if (!(c)) throw std::runtime_error(#c); } while (false)

namespace edui_plus::radio {
// Test-only Audio implementation. Player serializes calls to this instance.
std::atomic<unsigned> streams{}, disconnects{};
struct Audio::Impl { AudioStatus state; };
Audio::Audio(runtime::log_callback) : impl_(std::make_unique<Impl>()) {}
Audio::~Audio() = default;
AudioStatus Audio::status() const { return impl_->state; }
void Audio::volume(unsigned level) { impl_->state.volume = level; }
void Audio::pause(bool value) { impl_->state.paused = value; }
void Audio::play(std::wstring url, std::uint64_t id, unsigned seconds) {
  CHECK(!seconds);
  if (url == L"https://example.invalid/pending") {
    impl_->state.pending = id;
    return;
  }
  CHECK(url == L"https://example.invalid/one");
  impl_->state.current = id;
  ++streams;
}
AudioStatus Audio::cancel_pending() {
  impl_->state.pending = 0;
  return impl_->state;
}
void Audio::stop() {
  if (impl_->state.current) ++disconnects;
  impl_->state = {};
}
} // namespace edui_plus::radio

struct Fixture {
  fs::path root;
  ~Fixture() {
    std::error_code ec;
    for (auto file : {"config.ini", "config.radio-history.ini", "Journal.test.log"})
      fs::remove(root / file, ec);
    fs::remove(root, ec);
  }
};

int main() try {
  using namespace edui_plus::radio;
  const auto path = fs::temp_directory_path() / ("EDUI-radio-travel-" + std::to_string(GetCurrentProcessId()));
  CHECK(fs::create_directory(path));
  Fixture files{path};
  const auto ini = path / "config.ini";
  auto configure = [&](bool include_first) {
    std::ofstream out(ini);
    out << "[Radio]\ninclude_default_stations=0\n";
    if (include_first) out << "[Radio.Station.1]\nname=One\nurl=https://example.invalid/one\n";
    out << "[Radio.Station.2]\nname=Two\nurl=https://example.invalid/pending\n";
    CHECK(out.good());
  };
  auto events = [&](const char *records) {
    std::ofstream out(path / "Journal.test.log", std::ios::app);
    out << records << '\n';
    CHECK(out.good());
  };
  configure(true);
  events(R"({"event":"Disembark"})"); // Before refresh, ignore.
  Player player(ini, nullptr, path);
  auto op = [&](auto command) { return player.call(command); };
  auto wait = [](auto done) {
    auto until = std::chrono::steady_clock::now() + 3s;
    while (!done()) {
      CHECK(std::chrono::steady_clock::now() < until);
      std::this_thread::sleep_for(10ms);
    }
  };
  auto refresh = [&] { player.refresh(); wait([&]{ return !op("Loading"); }); };
  auto state = [&](int expected) { wait([&]{ return op("State") == expected; }); };
  auto unchanged = [&](int expected) {
    std::this_thread::sleep_for(200ms);
    CHECK(op("State") == expected);
  };
  constexpr auto walk = R"({"event":"Disembark","SRV":true}
{"event":"Music","MusicTrack":"NoTrack"})";
  constexpr auto board = R"({"event":"Embark","SRV":true,"Taxi":false})";
  refresh();
  CHECK(op("Count.1") == 2 && op("Play.1.0"));
  state(1);
  events(R"({"event":"LaunchSRV"}
{"event":"DockSRV"}
{"event":"LaunchFighter"}
{"event":"DockFighter"})");
  unchanged(1);
  CHECK(streams == 1 && disconnects == 0);
  CHECK(op("Play.1.1")); // New station is still connecting when we walk.
  state(3);
  events(walk);
  state(2);
  CHECK(op("Source") == 1 && op("Index") == 0 && op("Now.0") == op("Title.1.0.0"));
  events(walk);
  events(R"({"event":"Embark","Taxi":true})");
  unchanged(2);
  CHECK(streams == 1 && disconnects == 1);
  events(board);
  state(1);
  events(board);
  unchanged(1);
  CHECK(streams == 2 && disconnects == 1);
  CHECK(op("ToggleOnFoot"));
  events(walk);
  unchanged(1);
  events(board);
  unchanged(1);
  CHECK(streams == 2 && disconnects == 1 && op("ToggleOnFoot"));
  events(walk);
  state(2);
  CHECK(op("Stop"));
  events(board);
  unchanged(0);
  CHECK(op("Play.1.1"));
  events(walk);
  state(0); // Never reconnect a station that did not start.
  events(board);
  unchanged(0);
  CHECK(streams == 2 && disconnects == 2);
  for (auto reset : {R"({"event":"Died"})", R"({"event":"LoadGame"})", R"({"event":"Shutdown"})"}) {
    CHECK(op("Play.1.0"));
    state(1);
    events(walk);
    state(2);
    events(reset);
    state(0);
    events(board);
    unchanged(0);
  }
  CHECK(op("Play.1.0"));
  state(1);
  events(walk);
  state(2);
  configure(false);
  refresh();
  CHECK(op("Count.1") == 1 && op("Index") == -1);
  events(board);
  state(0);
  CHECK(streams == 6 && disconnects == 6);
  std::cout << "PASS offline station disconnect, reconnect, vehicles, opt-in, pending switch, stop, reset and removal\n";
} catch (std::exception const &e) {
  std::cerr << "FAIL " << e.what() << '\n';
  return 1;
}
