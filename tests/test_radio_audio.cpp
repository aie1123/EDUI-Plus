// This test uses silent local data only. It never contacts an audio service.
#include "features/radio/audio.h"
#include <windows.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using namespace edui_plus::radio;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

// Supply the same three optional exports as the game. Drive the real MFPlay
// worker and check the music requests without requiring a running game.
namespace AK::SoundEngine {
std::atomic<bool> ready{true}, muted{};
std::atomic<unsigned> writes{};
__declspec(dllexport) bool IsInitialized() { return ready; }
__declspec(dllexport) bool GetBackgroundMusicMute() { return muted; }
__declspec(dllexport) void MuteBackgroundMusic(bool value) {
  ++writes;
  muted = value;
}
}

struct Silence {
  fs::path path = fs::temp_directory_path() /
    (L"EDUI silent \u97f3\u4e50 " + std::to_wstring(GetCurrentProcessId()) + L".wav");
  explicit Silence(bool mp3 = false, unsigned frames = 45) {
    if (mp3) path.replace_extension(frames == 45 ? L".mp3" : L".long.mp3");
    CHECK(!fs::exists(path));
    std::ofstream out(path, std::ios::binary);
    if (mp3) {
      // MPEG-1 Layer III, 128 kb/s, 44.1 kHz, mono. Empty granules,
      // zero side information and no bit reservoir encode only silence.
      for (unsigned i=0; i<frames; ++i) {
        out.write("\xff\xfb\x90\xc0", 4);
        out << std::string(413, '\0');
      }
      CHECK(out.good());
      return;
    }
    auto number = [&](unsigned n, int bytes = 4) {
      for (int i = 0; i < bytes; ++i) out.put(static_cast<char>(n >> (8*i)));
    };
    constexpr unsigned length = 44100 * 2 * 8;
    out << "RIFF"; number(length + 36); out << "WAVEfmt "; number(16);
    number(1,2); number(1,2); number(44100); number(88200); number(2,2); number(16,2);
    out << "data"; number(length); out << std::string(length, '\0');
    CHECK(out.good());
  }
  ~Silence() { std::error_code ec; fs::remove(path, ec); }
};

int main() try {
  Silence silence;
  Silence mp3(true);
  Silence long_mp3(true, 300);
  namespace music = AK::SoundEngine;
  Audio audio;
  const auto wait = [&](auto done) {
    const auto until = std::chrono::steady_clock::now() + 6s;
    while (std::chrono::steady_clock::now() < until) {
      if (done(audio.status())) return;
      std::this_thread::sleep_for(10ms);
    }
    auto value = audio.status();
    std::cerr << "current=" << value.current << " pending=" << value.pending << " failed="
              << value.failed << " paused=" << value.paused << " remaining=" << value.remaining_seconds
              << "/" << value.duration_seconds << " error=0x" << std::hex << value.error << "\n";
    throw std::runtime_error("timed out waiting for media event");
  };
  CHECK(audio.status().current == 0 && audio.status().volume == 35);
  CHECK(!audio.status().remaining_seconds && !audio.status().duration_seconds);
  audio.volume(101);
  CHECK(audio.status().volume == 100);
  audio.volume(0);
  audio.play(silence.path.native(), 1);
  wait([](auto s){ return s.current == 1 && s.duration_seconds == 8 && s.remaining_seconds == 8; });
  CHECK(!music::muted && !music::writes);
  audio.volume(35);
  wait([](auto){ return music::muted.load(); });
  audio.pause(true);
  wait([](auto s){ return s.paused && !music::muted; });
  std::this_thread::sleep_for(1200ms);
  CHECK(audio.status().remaining_seconds == 8);
  audio.pause(false);
  wait([](auto s){ return !s.paused && s.current == 1 && s.remaining_seconds == 7 && music::muted; });
  audio.play(silence.path.native() + L".missing.mp3", 2);
  wait([](auto s){ return s.failed == 2 && s.current == 1 && s.error < 0; });
  CHECK(audio.status().duration_seconds == 8);
  for (unsigned i=3; i<=22; ++i) audio.play(silence.path.native(), i);
  wait([](auto s){ return s.current == 22 && !s.pending; });
  CHECK(music::muted && music::writes == 3);
  audio.stop();
  wait([](auto){ return !music::muted; });
  CHECK(music::writes == 4);
  CHECK(!audio.status().current && !audio.status().pending);
  CHECK(!audio.status().remaining_seconds && !audio.status().duration_seconds);
  audio.play(silence.path.native(), 23);
  audio.stop();
  std::this_thread::sleep_for(200ms);
  CHECK(!audio.status().current && !audio.status().pending);
  audio.play(mp3.path.native(), 24);
  wait([](auto s){ return s.current == 24 && s.duration_seconds == 2 && s.remaining_seconds > 0 && music::muted; });
  wait([](auto s){ return s.ended && !s.current && !s.error && !music::muted; });
  CHECK(!audio.status().remaining_seconds && !audio.status().duration_seconds);
  audio.play(L"https://", 25);
  wait([](auto s){ return s.failed == 25 && !s.current && s.error == E_INVALIDARG; });
  audio.play(L"http://example.invalid/live.mp3", 26);
  wait([](auto s){ return s.failed == 26 && !s.current && s.error == E_INVALIDARG; });
  CHECK(music::writes == 6 && !music::muted);
  audio.volume(0);
  auto check_start = [&](Silence const &track, unsigned id, unsigned resume, unsigned remaining) {
    audio.play(track.path.native(), id, resume);
    wait([&](auto s){ return s.current == id && s.duration_seconds; });
    auto s = audio.status();
    if (s.remaining_seconds != remaining)
      std::cerr << "id=" << id << " remaining=" << s.remaining_seconds << "/" << s.duration_seconds << "\n";
    CHECK(!s.failed && !s.paused && !s.volume && s.duration_seconds == 8 && s.remaining_seconds == remaining);
  };
  check_start(silence, 27, 4, 4);
  check_start(silence, 28, 5, 8); // exactly three seconds left
  check_start(silence, 29, UINT_MAX, 8);
  check_start(long_mp3, 30, 3, 5);
  check_start(long_mp3, 31, 0, 8);
  audio.volume(5);
  wait([](auto){ return music::muted.load(); });
  audio.volume(0);
  wait([](auto){ return !music::muted; });
  CHECK(music::writes == 8);
  audio.stop();
  audio.play(silence.path.native(), 33);
  wait([](auto s){ return s.current == 33; });
  audio.play(silence.path.native(), 34);
  const auto kept = audio.cancel_pending();
  CHECK(!kept.pending && (kept.current == 33 || kept.current == 34));
  audio.pause(true);
  wait([](auto s){ return s.paused; });
  std::this_thread::sleep_for(150ms);
  CHECK(audio.status().current == kept.current && !audio.status().pending);
  audio.stop();
  // Never clear an existing mute, even when the worker exits during playback.
  for (unsigned i = 0; i < 3; ++i) {
    music::ready = i != 0;
    music::muted = i == 1;
    {
      Audio session;
      session.play(silence.path.native(), 32);
      wait([&](auto){ return session.status().current == 32 && (i != 2 || music::muted); });
      std::this_thread::sleep_for(120ms);
      CHECK(music::muted == (i != 0));
    }
    CHECK(music::muted == (i == 1));
    CHECK(music::writes == (i == 2 ? 10u : 8u));
  }
  std::cout << "PASS game music mute and restore, pre-muted game, inactive engine, silent volume and worker teardown\n";
  std::cout << "PASS silent WAV + MP3, countdown, pause/resume, seek and bounds, failed switch, rapid selection, stop, cancel and EOF\n";
} catch (std::exception const &e) {
  std::cerr << "FAIL " << e.what() << "\n";
  return 1;
}
