// Offline catalog and numeric title bridge. All files are temporary fixtures.
#include "features/radio/catalog.h"
#include <windows.h>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace edui_plus::radio;
#define CHECK(c) do { if (!(c)) throw std::runtime_error(#c); } while (false)

std::string utf8(fs::path const &p) {
  auto s = p.u8string();
  return {reinterpret_cast<const char *>(s.data()), s.size()};
}

// AS3 Number arithmetic without shifts (shifts truncate to 32 bits).
std::wstring readback(std::wstring_view title) {
  std::wstring result;
  for (size_t i = 0; i <= title.size() / 3; ++i) {
    double n = title_chunk(title, i);
    CHECK(n >= 0 && n < 281474976710656.0);
    for (int j = 0; j < 3; ++j) {
      auto unit = static_cast<wchar_t>(std::fmod(n, 65536.0));
      if (!unit) return result;
      result.push_back(unit);
      n = std::floor(n / 65536.0);
    }
  }
  throw std::runtime_error("Missing title terminator");
}

struct Fixture {
  fs::path root;
  ~Fixture() { std::error_code ec; fs::remove_all(root, ec); }
};

int main() try {
  for (auto title : {L"", L"A", L"AB", L"ABC", L"ABCD", L"深空电台", L"深空🚀中文", L"\xffff\xffff\xffff"}) {
    CHECK(readback(title) == title);
    CHECK(title_chunk(title, SIZE_MAX) == 0);
  }
  std::wstring long_title(4096, L'音');
  CHECK(readback(long_title) == long_title);
  auto dir = fs::temp_directory_path() / (L"EDUI-radio-" + std::to_wstring(GetCurrentProcessId()));
  CHECK(fs::create_directory(dir));
  Fixture fixture{dir};
  fs::path ini = dir / L"EDUI-Plus.ini";
  auto music = dir / L"音乐 目录";
  auto second = dir / L"other";
  CHECK(fs::create_directories(music / L"nested"));
  CHECK(fs::create_directories(second));
  for (const wchar_t *file : {L"a.Mp3", L"B.wav", L"深空🚀中文.MP3", L"ignore.txt", L"nested/nested.wav"})
    std::ofstream(music / file) << "fixture";
  CHECK(fs::create_directory(music / L"folder.wav"));
  std::ofstream(second / "01.WAV") << "fixture";
  auto write = [&](std::string const &text) {
    std::ofstream file(ini, std::ios::binary);
    CHECK(file << text);
  };
  auto read = [&]() {
    std::ifstream file(ini, std::ios::binary);
    CHECK(file);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
  };
  Catalog list;
  CHECK(refresh_catalog(ini, list) && !fs::exists(ini));
  CHECK(list.default_source == Source::network && list.volume == 35);
  CHECK(list.local_mode == LocalMode::sequential && list.resume_local && !list.play_on_foot);
  const std::vector<Item> presets{
      {L"Radio Sidewinder", L"https://radiosidewinder.out.airtime.pro/radiosidewinder_a", {}},
      {L"Hutton Orbital Radio", L"https://quincy.torontocast.com/hutton", {}},
      {L"SomaFM - Deep Space One", L"https://ice6.somafm.com/deepspaceone-128-mp3", {}},
      {L"SomaFM - Space Station Soma", L"https://ice6.somafm.com/spacestation-128-mp3", {}},
      {L"SomaFM - Mission Control", L"https://ice4.somafm.com/missioncontrol-128-mp3", {}},
      {L"SomaFM - Groove Salad", L"https://ice6.somafm.com/groovesalad-128-mp3", {}}};
  CHECK(list.stations == presets);
  CHECK(save_preferences(ini, {}, {}) && !fs::exists(ini));
  CHECK(!save_preferences(ini, 101, {}) && !fs::exists(ini));
  CHECK(!save_preferences(ini, {}, static_cast<Source>(99)) && !fs::exists(ini));
  CHECK(!save_preferences(ini, {}, {}, static_cast<LocalMode>(99)) && !fs::exists(ini));
  CHECK(save_preferences(ini, 0, Source::galnet));
  CHECK(read() == "[Radio]\r\ndefault_source = galnet\r\nvolume = 0\r\n");
  CHECK(save_preferences(ini, 75, {}));
  CHECK(read() == "[Radio]\r\ndefault_source = galnet\r\nvolume = 75\r\n");
  CHECK(save_preferences(ini, {}, Source::network));
  CHECK(read() == "[Radio]\r\ndefault_source = network\r\nvolume = 75\r\n");
  CHECK(refresh_catalog(ini, list) && list.stations == presets && list.volume == 75);
  for (auto legacy : {"", "[EDUI-Plus]\nenabled=1\nlanguage=auto\n"}) {
    write(legacy);
    CHECK(refresh_catalog(ini, list) && list.stations == presets && read() == legacy);
  }
  // A configured station takes precedence over the same stream in the defaults.
  std::string custom = "[Radio.Station.1]\nname=Private\nurl=https://example.invalid/stream\n"
                       "[Radio.Station.2]\nname=Hutton\nurl=HTTPS://quincy.torontocast.com/hutton\n";
  write(custom);
  auto merged = presets;
  merged.erase(merged.begin() + 1);
  merged.insert(merged.begin(), {{L"Private", L"https://example.invalid/stream", {}},
                                 {L"Hutton", presets[1].source, {}}});
  CHECK(refresh_catalog(ini, list) && list.stations == merged && read() == custom);
  CHECK(save_preferences(ini, 50, Source::local));
  CHECK(refresh_catalog(ini, list) && list.stations == merged);
  CHECK(read() == custom + "[Radio]\ndefault_source = local\nvolume = 50\n");
  write(custom + "[Radio]\nlocal_mode = \"SHUFFLE\" ; mode\nresume_local=1 # seek\nvolume = 55\n");
  CHECK(refresh_catalog(ini, list) && list.local_mode == LocalMode::shuffle && list.resume_local);
  CHECK(save_preferences(ini, {}, {}, LocalMode::repeat_all, false));
  CHECK(read() == custom + "[Radio]\nlocal_mode = \"repeat_all\" ; mode\nresume_local=0 # seek\nvolume = 55\n");
  CHECK(refresh_catalog(ini, list) && list.local_mode == LocalMode::repeat_all && !list.resume_local);
  CHECK(save_preferences(ini, {}, {}, LocalMode::repeat_one));
  CHECK(refresh_catalog(ini, list) && list.local_mode == LocalMode::repeat_one && !list.resume_local);
  CHECK(save_preferences(ini, {}, {}, {}, {}, true));
  CHECK(refresh_catalog(ini, list) && list.play_on_foot && !list.resume_local);
  CHECK(save_preferences(ini, {}, {}, {}, {}, false));
  CHECK(refresh_catalog(ini, list) && !list.play_on_foot && !list.resume_local);
  write("[Radio]\ninclude_default_stations = 0\n");
  CHECK(refresh_catalog(ini, list) && list.stations.empty());
  CHECK(save_preferences(ini, 25, {}) && refresh_catalog(ini, list) && list.stations.empty());
  write("[Radio]\ninclude_default_stations = 1\n");
  CHECK(refresh_catalog(ini, list) && list.stations == presets);
  std::string folders = "\r\n[Radio.Folder.10]\r\npath=" + utf8(second) +
      "\r\n[Radio.Folder.2]\r\nname=歌单\r\npath=\"" + utf8(music) + "\"\r\n";
  std::string valid =
      "\xef\xbb\xbf[EDUI-Plus]\r\nenabled=1\r\n[Radio]\r\nDefault_Source = LOCAL\r\nvolume=100\r\n"
      "include_default_stations=0\r\n[Radio.Station.12]\r\nname=Second\r\nurl=https://example.invalid/stream\r\n"
      "[Radio.Station.2]\r\nname=深空🚀中文\r\nurl=HTTPS://example.invalid/a?b=x;y=z\r\n";
  write(valid + folders);
  CHECK(refresh_catalog(ini, list));
  CHECK(list.default_source == Source::local && list.volume == 100);
  CHECK(list.stations.size() == 2 && readback(list.stations[0].title) == L"深空🚀中文");
  CHECK(list.stations[0].source == L"https://example.invalid/a?b=x;y=z");
  CHECK(list.tracks.size() == 4 && list.tracks[0].title == L"a.Mp3" && list.tracks[1].title == L"B.wav");
  CHECK(list.tracks[2].folder == L"歌单" && fs::exists(list.tracks[2].source));
  CHECK(list.tracks[3].title == L"01.WAV");
  auto copy = list;
  auto address = list.tracks.data();
  CHECK(refresh_catalog(ini, list) && list.tracks.data() == address);
  for (auto bad : {"[Radio]\nvolume=-1", "[Radio]\nvolume=101", "[Radio]\ndefault_source=ftp",
                   "[Radio]\ninclude_default_stations=2", "[Radio]\ninclude_default_stations=bad",
                   "[Radio]\nlocal_mode=garbage", "[Radio]\nresume_local=2",
                   "[Radio]\nplay_on_foot=2", "[Radio]\nplay_on_foot=0\nplay_on_foot=1",
                   "[Radio.Station.2]\nname=x", "[Radio.Station.3]\nname=x\nurl=http://example.invalid",
                   "[Radio.Station.3]\nname=x\nurl=https://user@example.invalid",
                   "[Radio.Station.0]\nurl=https://example.invalid\nname=zero", "[Radio]\nx=\xff",
                   "[Radio.Folder.2]\npath=relative", "[Radio.Folder.4]\npath=relative",
                   "[Radio.Folder.1]\npath=\\\\server\\share", "[Radio]\nvolume=1\nvolume=2"}) {
    write(bad + folders);
    CHECK(!refresh_catalog(ini, list) && list == copy);
    CHECK(!save_preferences(ini, 65, Source::local) && read() == bad + folders);
  }
  for (auto bad : {"[Radio]\nVOLUME = 21\nvolume=20", "[Radio]\nvolume=1\n[ RADIO ]\nvolume=2",
                   "not an INI", "[Radio]\rvolume=10\r", "[Radio\nvolume=12",
                   "[Radio]\nvolume=100 ; note\n[Radio.Station.1]\nname=incomplete",
                   "[Radio.Folder.1]\npath=D:\\Audio\n[Radio.Folder.001]\npath=D:\\Other"}) {
    write(bad);
    CHECK(!save_preferences(ini, 20, Source::network) && read() == bad);
  }
  for (auto const &bad : {std::string("[Radio]\nvolume=1\0more", 21), std::string(1024 * 1024 + 1, ';'),
                          std::string(1024 * 1024, ';')}) {
    write(bad);
    CHECK(!save_preferences(ini, 0, {}) && read() == bad);
  }
  std::string head = "\xef\xbb\xbf[EDUI-Plus]\r\nlanguage = zh-CN\r\nnext_dll =\r\n"
                     "; https://example.invalid/注释🚀\n[ rADio  ]\r\n \tVolume\t =  \"";
  std::string middle = "\"  ; 音量\r\n# default_source=local\r\nDefault_SOURCE = ";
  std::string tail = "\t # 来源\r\n[Radio.Station.1]\r\nname=电台\r\n"
                     "url=https://example.invalid/live;x=y#z" + folders + "[Other]\nkey = 保留";
  write(head + "005" + middle + "GalNet" + tail);
  CHECK(refresh_catalog(ini, list) && list.volume == 5 && list.default_source == Source::galnet);
  CHECK(list.stations.front().source == L"https://example.invalid/live;x=y#z");
  auto stamp = fs::last_write_time(ini);
  CHECK(save_preferences(ini, 5, Source::galnet) && fs::last_write_time(ini) == stamp);
  CHECK(read() == head + "005" + middle + "GalNet" + tail);
  CHECK(save_preferences(ini, 100, Source::local));
  CHECK(read() == head + "100" + middle + "local" + tail);
  // An external edit since the last refresh must survive a one-field update.
  write(head + "19" + middle + "local" + tail + "\nnew=1");
  CHECK(save_preferences(ini, {}, Source::network));
  CHECK(read() == head + "19" + middle + "network" + tail + "\nnew=1");
  CHECK(refresh_catalog(ini, list) && list.volume == 19 && list.default_source == Source::network);
  CHECK(list.tracks == copy.tracks);
  write("[Other]\nname=保留");
  CHECK(save_preferences(ini, 99, {}));
  CHECK(read() == "[Other]\nname=保留\n[Radio]\nvolume = 99");
  CHECK(save_preferences(ini, 0, Source::galnet));
  CHECK(read() == "[Other]\nname=保留\n[Radio]\ndefault_source = galnet\nvolume = 0");
  write("\xef\xbb\xbf[Radio]");
  CHECK(save_preferences(ini, {}, Source::local));
  CHECK(read() == "\xef\xbb\xbf[Radio]\r\ndefault_source = local");
  write("[Radio]\n[Other]\nx=\n");
  CHECK(save_preferences(ini, 35, Source::network));
  CHECK(read() == "[Radio]\ndefault_source = network\nvolume = 35\n[Other]\nx=\n");
  auto before = read();
  CHECK(SetFileAttributesW(ini.c_str(), FILE_ATTRIBUTE_READONLY));
  bool readonly = save_preferences(ini, 10, {});
  CHECK(SetFileAttributesW(ini.c_str(), FILE_ATTRIBUTE_NORMAL));
  CHECK(!readonly && read() == before);
  for (auto access : {DWORD(GENERIC_READ), DWORD(GENERIC_WRITE)}) {
    auto file = CreateFileW(ini.c_str(), access, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    bool changed = save_preferences(ini, 10, {});
    CloseHandle(file);
    CHECK(!changed && read() == before);
    for (auto const &entry : fs::directory_iterator(dir)) CHECK(entry.path().extension() != L".tmp");
  }
  auto link = dir / L"hardlink.ini";
  fs::create_hard_link(ini, link);
  CHECK(!save_preferences(ini, 1, {}) && read() == before);
  fs::remove(link);
  write(folders);
  CHECK(refresh_catalog(ini, list));
  CHECK(list.default_source == Source::network && list.stations == presets && list.volume == 35);
  auto extended = fs::path(L"\\\\?\\" + dir.native());
  auto deep = extended / std::wstring(130, L'深') / std::wstring(130, L'空');
  CHECK(fs::create_directories(deep));
  std::ofstream(deep / L"长路径.wav") << "fixture";
  write("[Radio.Folder.1]\npath=" + utf8(deep).substr(4));
  CHECK(refresh_catalog(ini, list) && list.tracks.size() == 1);
  CHECK(list.tracks[0].source == (deep / L"长路径.wav").native().substr(4));
  CHECK(fs::exists(L"\\\\?\\" + list.tracks[0].source));
  fs::remove_all(deep.parent_path());
  std::cout << "PASS six default stations, custom priority, opt-out, UTF-8 INI, preference merge and rollback, folders, local-only scan, long path, UTF-16 title chunks\n";
  return 0;
} catch (std::exception const &e) {
  std::cerr << e.what() << '\n';
  return 1;
}
