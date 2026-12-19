// Exercise the same numeric calls as the native panel using silent WAVs.
#include "features/radio/player.h"
#include <windows.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

namespace fs = std::filesystem;
using namespace edui_plus::radio;
using namespace std::chrono_literals;
#define CHECK(c) do { if (!(c)) throw std::runtime_error(#c); } while (false)

struct Files {
  fs::path root;
  ~Files() {
    std::error_code ec;
    for (auto file : {"config.ini", "config.radio-history.ini", "A.wav", "B.mp3", "C.wav", "D.wav", "00.wav",
                      "Journal.test.log"})
      fs::remove(root / file, ec);
    fs::remove(root, ec);
  }
};

void silence(fs::path const &path, unsigned seconds) {
  std::ofstream out(path, std::ios::binary);
  auto number = [&](unsigned n, int bytes = 4) {
    for (int i = 0; i < bytes; ++i) out.put(static_cast<char>(n >> (8*i)));
  };
  const unsigned length = 44100 * 2 * seconds;
  out << "RIFF"; number(length + 36); out << "WAVEfmt "; number(16);
  number(1,2); number(1,2); number(44100); number(88200); number(2,2); number(16,2);
  out << "data"; number(length); out << std::string(length, '\0');
  CHECK(out.good());
}

void test_exit(fs::path const &path) {
  CHECK(fs::create_directory(path));
  Files files{path};
  const auto ini = path / "config.ini";
  const auto journal = path / "Journal.test.log";
  auto directory = path.u8string();
  std::ofstream(ini, std::ios::binary)
      << "[Radio]\nvolume=0\nlocal_mode=repeat_one\n[Radio.Folder.1]\npath="
      << reinterpret_cast<char const *>(directory.c_str()) << "\n";
  silence(path / "A.wav", 30);
  auto append = [&](const char *text) {
    std::ofstream out(journal, std::ios::binary | std::ios::app);
    out << text;
    CHECK(out.good());
  };
  append("{\"event\":\"Shutdown\"}\r\n"); // Stale on attachment.
  Player player(ini, nullptr, path);
  auto wait = [&](auto predicate) {
    const auto until = std::chrono::steady_clock::now() + 3s;
    while (!predicate()) {
      CHECK(std::chrono::steady_clock::now() < until);
      std::this_thread::sleep_for(10ms);
    }
  };
  player.refresh();
  wait([&]{ return !player.call("Loading"); });
  CHECK(player.call("Play.2.0"));
  wait([&]{ return player.call("State") == 1; });
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  append("{\"event\":\"ReceiveText\",\"Message\":\"Shutdown\",\"data\":{\"event\":\"Shutdown\"}}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  CHECK(!player.call("PlayOnFoot"));
  for (auto event : {"LaunchSRV", "DockSRV", "LaunchFighter", "DockFighter"}) {
    const auto record = std::string("{\"event\":\"") + event + "\"}\n";
    append(record.c_str());
    std::this_thread::sleep_for(150ms);
    CHECK(player.call("State") == 1);
  }
  append("{\"event\":\"ReceiveText\",\"data\":{\"event\":\"Disembark\"}}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  append("{\"event\":\"Disemb");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  append("ark\",\"SRV\":false,\"Taxi\":false}\r\n{\"event\":\"Music\",\"MusicTrack\":\"NoTrack\"}\n");
  wait([&]{ return player.call("State") == 2; });
  const auto remaining = player.call("Remaining");
  append("{\"event\":\"Embark\",\"Taxi\":true}\n{\"event\":\"Disembark\",\"Taxi\":true}\n");
  std::this_thread::sleep_for(1200ms);
  CHECK(player.call("State") == 2 && player.call("Remaining") == remaining);
  append("{\"event\":\"Embark\",\"SRV\":true,\"Taxi\":false}\n");
  wait([&]{ return player.call("State") == 1; });
  CHECK(player.call("Remaining") >= remaining-1);
  CHECK(player.call("Toggle"));
  wait([&]{ return player.call("State") == 2; });
  append("{\"event\":\"Disembark\"}\n");
  std::this_thread::sleep_for(180ms);
  append("{\"event\":\"Embark\"}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 2);
  CHECK(player.call("Toggle"));
  wait([&]{ return player.call("State") == 1; });
  CHECK(player.call("ToggleOnFoot") && player.call("PlayOnFoot"));
  append("{\"event\":\"Disembark\",\"SRV\":true}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  append("{\"event\":\"Embark\"}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("ToggleOnFoot") && !player.call("PlayOnFoot"));
  append("{\"event\":\"Disembark\",\"SRV\":true}\n");
  wait([&]{ return player.call("State") == 2; });
  append("{\"event\":\"Embark\",\"Taxi\":false,\"SRV\":false}\n");
  wait([&]{ return player.call("State") == 1; });
  append("{\"event\":\"Disembark\"}\n");
  wait([&]{ return player.call("State") == 2; });
  CHECK(player.call("Stop"));
  append("{\"event\":\"Embark\"}\n");
  std::this_thread::sleep_for(180ms);
  CHECK(!player.call("State"));
  CHECK(player.call("Play.2.0"));
  wait([&]{ return player.call("State") == 1; });
  std::cout << "PASS on-foot pause, resume, SRV, fighter, taxi, opt-in, manual pause and stop\n";
  append("{ \"timestamp\":\"2026-01-01T00:01:00Z\", \"event\":\"Shut");
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1);
  const auto start = std::chrono::steady_clock::now();
  append("down\" }\r\n");
  wait([&]{ return !player.call("State"); });
  auto delay = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
  CHECK(delay < 1s);
  std::this_thread::sleep_for(200ms);
  CHECK(!player.call("Source") && !player.call("Failed") && player.call("Last.2") == 0);
  CHECK(player.call("Play.2.0"));
  wait([&]{ return player.call("State") == 1; });
  std::this_thread::sleep_for(180ms);
  CHECK(player.call("State") == 1 && player.call("Stop"));
  std::cout << "PASS fresh Journal Shutdown stopped repeat-one playback in " << delay.count()
            << " ms, ignored stale, unrelated and partial records, replay allowed\n";
}

void test_restart(fs::path const &path) {
  CHECK(fs::create_directory(path));
  Files files{path};
  const auto ini = path / "config.ini";
  const auto directory = path.u8string();
  std::ofstream(ini, std::ios::binary)
      << "[Radio]\ndefault_source=local\nvolume=0\n[Radio.Folder.1]\npath="
      << reinterpret_cast<char const *>(directory.c_str()) << "\n";
  silence(path / "C.wav", 15);
  auto wait = [](auto done) {
    const auto until = std::chrono::steady_clock::now() + 7s;
    while (!done()) {
      CHECK(std::chrono::steady_clock::now() < until);
      std::this_thread::sleep_for(10ms);
    }
  };
  auto load = [&](Player &p) {
    p.refresh();
    wait([&] { return !p.call("Loading"); });
    CHECK(p.call("Revision") == 1 && !p.call("Failed") && !p.call("State"));
    CHECK(p.call("Count.1") == 6 && !p.call("Now.0"));
  };
  double remaining{};
  {
    Player p(ini);
    load(p);
    CHECK(p.call("Default") == 2 && p.call("Last.1") == -1 && p.call("Last.2") == -1);
    CHECK(!p.call("PlayOnFoot") && p.call("ToggleOnFoot") && p.call("PlayOnFoot"));
    CHECK(p.call("Play.2.0.1"));
    wait([&] { return p.call("State") == 1 && p.call("Duration") == 15 &&
                      p.call("Remaining") > 0 && p.call("Remaining") <= 13; });
    CHECK(p.call("Toggle"));
    wait([&] { return p.call("State") == 2; });
    remaining = p.call("Remaining");
    CHECK(remaining >= 12 && remaining <= 13 && p.call("Last.2") == 0);
    CHECK(p.call("Stop") && p.call("VolumeUp") && p.call("Browse.1"));
  }
  CHECK(fs::exists(path / "config.radio-history.ini"));
  silence(path / "00.wav", 1); // The saved file now occupies row 1.
  {
    Player p(ini);
    load(p);
    CHECK(p.call("Volume") == 5 && p.call("Default") == 1);
    CHECK(p.call("PlayOnFoot"));
    CHECK(p.call("Last.1") == -1 && p.call("Last.2") == 1);
    CHECK(!p.call("Source") && !p.call("Now.0") && !p.call("Remaining"));
    CHECK(p.call("Browse.2") && p.call("Play.2.1.1"));
    wait([&] { return p.call("State") == 1 && p.call("Duration") == 15; });
    CHECK(p.call("Remaining") == remaining && p.call("Now.0") == p.call("Title.2.1.0"));
    CHECK(p.call("ResumeLocal") && !p.call("LocalMode"));
    CHECK(p.call("Toggle") && p.call("ToggleResume") && !p.call("ResumeLocal"));
    wait([&] { return p.call("State") == 2; });
    CHECK(p.call("Restart"));
    wait([&] { return p.call("State") == 1 && p.call("Remaining") == 15; });
    CHECK(p.call("Index") == 1 && p.call("NextMode") && p.call("LocalMode") == 1);
    wait([&] { return p.call("Remaining") <= 13; });
    CHECK(p.call("Stop") && p.call("Browse.0"));
    CHECK(!p.call("Restart"));
  }
  {
    Player p(ini);
    load(p);
    CHECK(p.call("LocalMode") == 1 && !p.call("ResumeLocal") && p.call("Last.2") == 1);
    CHECK(p.call("Play.2.1.1"));
    wait([&] { return p.call("State") == 1 && p.call("Duration") == 15; });
    CHECK(p.call("Remaining") == 15);
    CHECK(p.call("Stop") && p.call("ToggleResume") && p.call("ResumeLocal"));
  }
  CHECK(fs::remove(path / "C.wav"));
  {
    Player p(ini);
    load(p);
    CHECK(p.call("Default") == 0 && p.call("Last.2") == -1);
    CHECK(p.call("ResumeLocal"));
  }
  std::cout << "PASS restart, volume, source, reordered last track, manual resume, replay from zero, saved settings and missing file\n";
}

void test_modes(fs::path const &path) {
  CHECK(fs::create_directory(path));
  Files files{path};
  const auto ini = path / "config.ini";
  const auto directory = path.u8string();
  std::ofstream(ini, std::ios::binary)
      << "[Radio]\ndefault_source=local\nvolume=0\n[Radio.Folder.1]\npath="
      << reinterpret_cast<char const *>(directory.c_str()) << "\n";
  silence(path / "A.wav", 5);
  silence(path / "C.wav", 5);
  silence(path / "D.wav", 1);
  Player player(ini);
  auto op = [&](auto command) { return player.call(command); };
  auto wait = [&](auto done) {
    const auto until = std::chrono::steady_clock::now() + 5s;
    while (!done()) {
      CHECK(std::chrono::steady_clock::now() < until);
      std::this_thread::sleep_for(10ms);
    }
  };
  auto playing = [&] { return op("State") == 1 && op("Duration") > 0; };
  auto row = [&] { wait(playing); return static_cast<int>(op("Index")); };
  player.refresh();
  wait([&] { return !op("Loading"); });
  CHECK(op("Count.2") == 3 && !op("LocalMode") && !op("Restart"));
  CHECK(op("NextMode") && op("LocalMode") == 1);
  CHECK(op("Play.2.0") && row() == 0);
  CHECK(op("Next"));
  const int second = row();
  CHECK(op("Next"));
  const int third = row();
  const std::set<int> round{0, second, third};
  CHECK(round.size() == 3);
  CHECK(op("Prev") && row() == second);
  CHECK(op("Next") && row() == third);
  CHECK(op("Play.2.2") && row() == 2);
  wait([&] { return playing() && op("Index") != 2; });
  CHECK(op("NextMode") && op("LocalMode") == 2);
  CHECK(op("Play.2.2") && row() == 2);
  wait([&] { return playing() && op("Index") == 0; });
  CHECK(op("NextMode") && op("LocalMode") == 3);
  CHECK(op("Play.2.2") && row() == 2);
  // Observe a real EOF, followed by another play of the same row.
  wait([&] { return op("State") == 3; });
  CHECK(row() == 2);
  CHECK(op("Next") && row() == 0);
  CHECK(op("Prev") && row() == 2);
  CHECK(op("NextMode") && !op("LocalMode"));
  wait([&] { return !op("State"); });
  CHECK(!op("Failed") && !op("Restart"));
  std::cout << "PASS shuffle traversal, previous, automatic next, repeat all, repeat one, manual skip and sequential end\n";
}

int main() try {
  const auto path = fs::temp_directory_path() / ("EDUI-radio-player-" + std::to_string(GetCurrentProcessId()));
  CHECK(fs::create_directory(path));
  Files files{path};
  auto ini = path / "config.ini";
  silence(path / "A.wav", 1);
  std::ofstream(path / "B.mp3") << "invalid";
  silence(path / "C.wav", 8);

  auto configure = [&](bool valid) {
    std::ofstream out(ini, std::ios::binary);
    auto directory = path.u8string();
    out << "[Radio]\ndefault_source=local\nvolume=" << (valid ? 0 : 999) <<
           "\n[Radio.Station.1]\nname=\xe6\xb7\xb1\xe7\xa9\xba FM\nurl=https://example.invalid/live.mp3\n"
           "[Radio.Folder.1]\npath=" << reinterpret_cast<char const *>(directory.c_str()) << "\n";
    CHECK(out.good());
  };
  configure(true);
  Player player(ini);
  auto call = [&](auto name) { return player.call(name); };
  auto wait = [&](auto done) {
    auto until = std::chrono::steady_clock::now() + 7s;
    while (!done()) {
      if (std::chrono::steady_clock::now() >= until) {
        std::cerr << "state=" << call("State") << " index=" << call("Index")
                  << " failed=" << call("Failed") << "\n";
        throw std::runtime_error("timeout");
      }
      std::this_thread::sleep_for(10ms);
    }
  };
  auto reload = [&] {
    player.refresh();
    wait([&] { return !call("Loading"); });
  };
  CHECK(!call("State") && !call("Revision") && !call("Toggle"));
  reload();
  CHECK(call("Revision") == 1 && call("Default") == 2 && call("Volume") == 0);
  CHECK(call("Count.1") == 7 && call("Count.2") == 3 && !call("State"));
  CHECK(call("Title.1.0.0") == 0x00207a7a6df1ULL && call("Title.1.0.1") == 0x004d0046);
  CHECK(!call("Title.1.0.2") && call("Index") == -1 && !call("Now.0"));
  for (auto op : {"Title.1.0.", "Title.0.0.0", "Play.2.0.99", "Play.0.0", "Play.2.1junk",
                  "Play.2.3", "Play.2.0.", "Title.2.4294967296.0", "Play.2.0.1.0"})
    CHECK(!call(op));
  CHECK(call("VolumeUp") && call("Volume") == 5);
  reload();
  CHECK(call("Revision") == 1 && call("Volume") == 5 && !call("State"));
  CHECK(call("VolumeDown") && !call("Volume"));
  CHECK(call("Play.2.2.1"));
  wait([&] { return call("State") == 1 && call("Duration") == 8; });
  CHECK(call("Index") == 2 && call("Source") == 2 && call("Now.0") == call("Title.2.2.0"));
  CHECK(call("Toggle"));
  wait([&] { return call("State") == 2; });
  CHECK(call("Toggle"));
  wait([&] { return call("State") == 1; });
  CHECK(call("Prev"));
  wait([&] { return call("Failed") && call("State") == 1; });
  CHECK(call("Index") == 2 && call("Duration") == 8);
  CHECK(call("Next"));
  wait([&] { return call("Index") == 0 && call("State") == 1; });
  // Auto-advance from A skips broken B without looping back to A.
  wait([&] { return call("Index") == 2 && call("State") == 1 && !call("Failed"); });
  configure(false);
  reload();
  CHECK(call("Failed") && call("Revision") == 1 && call("Count.2") == 3 && call("State") == 1);
  silence(path / "D.wav", 1);
  configure(true);
  reload();
  CHECK(!call("Failed") && call("Revision") == 2 && !call("Play.2.0.1"));
  CHECK(call("State") == 1 && call("Index") == 2 && call("Count.2") == 4);
  CHECK(call("Stop") && !call("State") && call("Index") == -1 && !call("Now.0"));
  CHECK(call("Toggle"));
  wait([&] { return call("State") == 1 && call("Index") == 2; });
  // Re-reading a playlist after inserting a track before C must preserve
  // C and its paused state, not pick the new item at C's previous index.
  CHECK(call("Toggle"));
  wait([&] { return call("State") == 2; });
  silence(path / "00.wav", 1);
  reload();
  CHECK(call("Revision") == 3 && call("Index") == 3 && call("State") == 2);
  CHECK(call("Now.0") == call("Title.2.3.0") && !call("Play.2.2.2"));
  CHECK(fs::remove(path / "00.wav"));
  reload();
  CHECK(call("Revision") == 4 && call("Index") == 2 && call("State") == 2);
  CHECK(call("Play.2.3"));
  wait([&] { return call("State") == 1 && call("Index") == 3; });
  wait([&] { return !call("State") && !call("Source") && !call("Duration"); });
  CHECK(call("Play.2.0") && call("Stop"));
  std::this_thread::sleep_for(300ms);
  CHECK(!call("State") && !call("Source"));
  std::cout << "PASS player catalog, UTF-16, refresh and version guard, pause, volume, failed switch, auto-next and stop\n";
  test_restart(path / "history");
  test_modes(path / "modes");
  test_exit(path / "exit");
} catch (std::exception const &e) {
  std::cerr << "FAIL " << e.what() << '\n';
  return 1;
}
