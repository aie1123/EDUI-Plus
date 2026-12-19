// Exercise the producer and the real observer in an isolated loader directory.
#include "probe/bridge.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace probe = edui_plus::probe;
namespace fs = std::filesystem;

#define CHECK(expr) do { if (!(expr)) { std::cerr << "FAILED " #expr "\n"; return 1; } } while (false)

int wmain(int argc, wchar_t **argv) {
  CHECK(argc == 2);
  CHECK(!probe::active());
  probe::event("SelectFilters");
  auto module = LoadLibraryW(argv[1]);
  CHECK(module);
  auto address = GetProcAddress(module, "EDUIProbeSubscribeV1");
  CHECK(address);
  probe::detail::subscribe_fn subscribe{};
  std::memcpy(&subscribe, &address, sizeof(subscribe));
  CHECK(!subscribe(2, sizeof(probe::detail::record), probe::detail::role::standalone));
  CHECK(!subscribe(1, 0, probe::detail::role::standalone));
  CHECK(probe::connect());
  CHECK(probe::active());
  CHECK(!probe::connect());

  probe::event(nullptr);
  probe::event("TextInputBegin");
  probe::event("SelectFilters.private");
  probe::event("EDUI-Plus.Search.MarketMatch.private");
  probe::locale("private");
  probe::locale("zh-CN");
  constexpr char movie[] = "CFX_private_fixture";
  probe::panel("C:\\private:gfx", movie, sizeof(movie) - 1, probe::stage::observed);
  probe::panel("private\r\n:gfx", movie, sizeof(movie) - 1, probe::stage::observed);
  probe::panel("private:txt", movie, sizeof(movie) - 1, probe::stage::observed);
  for (unsigned i = 0; i < 1024; ++i) {
    probe::event("SelectFilters");
    probe::panel("CockpitInternalPanel2:gfx", movie, sizeof(movie) - 1, probe::stage::observed);
  }
  probe::panel("TradeCargoMenu2:gfx", nullptr, 0, probe::stage::observed);
  probe::panel("TradeCargoMenu2:gfx", movie, sizeof(movie) - 1, probe::stage::replaced);
  probe::status(probe::state::ready);
  for (int i = 0; i < 250; ++i) {
    std::ifstream file(fs::path(L"logs") / L"EDUI-Probe.jsonl");
    std::string log{std::istreambuf_iterator<char>(file), {}};
    if (log.find("\"name\":\"ready\"") != std::string::npos) return 0;
    Sleep(10);
  }
  std::cerr << "Writer timed out\n";
  return 1;
}
