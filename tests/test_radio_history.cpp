// Isolated fixtures only. Neither the original configuration nor media are needed.
#include "features/radio/history.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace edui_plus::radio;
#define CHECK(c) do { if (!(c)) throw std::runtime_error(#c); } while (false)

namespace {
struct Fixture {
  fs::path root;
  ~Fixture() { std::error_code ec; fs::remove_all(root, ec); }
};

std::string contents(fs::path const &path) {
  std::ifstream file(path, std::ios::binary);
  CHECK(file);
  return {std::istreambuf_iterator<char>(file), {}};
}
} // namespace

int main() try {
  Item station{L"Private Station", L"https://example.invalid/live?x=one", {}};
  Item track{L"Private Track", L"D:\\Example\\音乐🚀.wav", L"Private Folder"};
  const auto url = media_key(station), file = media_key(track);
  CHECK(url == "268f4f64776c22ed05fa29767d4c51089360bcfb1a86f43efebabfd4060669de");
  CHECK(file == "615e5b2e328c589465d6e53f83c4dd8e410d977d939f32e26a777c2a5af0404e");
  CHECK(media_key({L"Renamed", track.source, {}}) == file);
  CHECK(media_key({}).empty());

  auto dir = fs::temp_directory_path() / (L"EDUI-history-音乐-" + std::to_wstring(GetCurrentProcessId()));
  CHECK(fs::create_directory(dir));
  Fixture fixture{dir};
  auto ini = dir / L"EDUI-Plus.ini";
  auto history = dir / L"EDUI-Plus.radio-history.ini";
  CHECK(read_history(ini).empty() && fs::is_empty(dir));
  CHECK(!write_history({}, {}) && read_history({}).empty());
  std::ofstream(ini, std::ios::binary) << "unchanged";
  History valid{{Source::local, file, 345}, {Source::network, url, 0}};
  CHECK(write_history(ini, valid));
  CHECK(read_history(ini) == valid && contents(ini) == "unchanged");
  auto saved = contents(history);
  CHECK(saved.find(file) != saved.npos && saved.find(url) != saved.npos);
  for (auto secret : {"Private", "Example", "example.invalid", "https:", ".wav", "音乐"})
    CHECK(saved.find(secret) == saved.npos);

  // A locked destination must survive a failed replacement, with no orphaned temp file.
  HANDLE lock = CreateFileW(history.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  CHECK(lock != INVALID_HANDLE_VALUE);
  bool replaced = write_history(ini, {});
  CloseHandle(lock);
  CHECK(!replaced && contents(history) == saved);
  for (const auto &entry : fs::directory_iterator(dir))
    CHECK(entry.path() == ini || entry.path() == history);

  for (auto bad : {HistoryEntry{Source::network, "https://example.invalid", 0},
                   HistoryEntry{Source::local, std::string(64, 'z'), 0},
                   HistoryEntry{static_cast<Source>(17), file, 1}}) {
    CHECK(!write_history(ini, {valid.front(), bad}) && contents(history) == saved);
  }
  // An older duplicate in an existing file must never rewind the newest progress.
  auto duplicate = saved;
  duplicate.replace(duplicate.find(url), url.size(), file);
  duplicate.replace(duplicate.find("network"), 7, "local");
  std::ofstream(history, std::ios::binary) << duplicate;
  CHECK(read_history(ini) == History{valid.front()});
  auto damage = [&](std::string data) {
    std::ofstream(history, std::ios::binary) << data;
    CHECK(read_history(ini).empty());
  };
  damage(saved.substr(0, saved.find("2=network")));
  damage(saved.substr(0, saved.find(url)));
  damage(saved.substr(0, saved.size() - 1));
  damage(saved + "unexpected");
  damage(std::string(10000, 'x'));
  for (auto bad : {"-1", "+0", "", "10x", "4294967296"})
    damage(std::string(saved).replace(saved.find("345"), 3, bad));
  damage(std::string(saved).replace(saved.find("network"), 7, "unknown"));
  damage(std::string(saved).replace(saved.find(url), 1, "g"));

  History many = valid;
  many.push_back({Source::local, file, 1});
  for (unsigned i = 0; i < 30; ++i)
    many.push_back({Source::local, media_key({{}, L"D:\\Fixture\\" + std::to_wstring(i), {}}), i});
  CHECK(write_history(ini, many));
  many.erase(many.begin() + 2);
  many.resize(20);
  CHECK(read_history(ini) == many);
  CHECK(write_history(ini, {}) && read_history(ini).empty());
  auto custom = dir / L"config.ini";
  CHECK(write_history(custom, valid) && read_history(custom) == valid);
  CHECK(fs::exists(dir / "config.radio-history.ini") && !fs::exists(custom));
  CHECK(contents(ini) == "unchanged");
  std::cout << "PASS private UTF-16 media IDs, bounded newest-first history, bad data and atomic replacement\n";
  return 0;
} catch (std::exception const &e) {
  std::cerr << e.what() << '\n';
  return 1;
}
