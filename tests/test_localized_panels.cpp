// Use the same codec, recipe selector and size limit as the player DLL.
#include "scaleform/scaleform_resource_patch.cpp"
#include "features/navigation_search/search_keyboard.cpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace lang = edui_plus::localization;
using namespace edui_plus::scaleform_resource_patch;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while (false)

Bytes read_movie(fs::path const &path) {
  std::ifstream stream(path, std::ios::binary);
  CHECK(stream);
  return {std::istreambuf_iterator<char>(stream), {}};
}

void test_selection() {
  const auto started = fs::file_time_type::clock::now() - std::chrono::minutes(1);
  auto dir = fs::temp_directory_path() / ("EDUI-Plus-locale-" + std::to_string(GetCurrentProcessId()));
  CHECK(fs::create_directory(dir));
  auto test = [&](std::wstring_view value, std::wstring_view launcher = {}) {
    return lang::resolve(value, dir, dir, started, launcher);
  };
  CHECK(test(L"auto").code == "en-GB");
  CHECK(test(L"auto", L"German").code == "de-DE");
  CHECK(test(L"auto", L"Portuguese/Brazil").code == "pt-BR");
  CHECK(test(L"FR-fr", L"German").code == "fr-FR");
  CHECK(test(L"invalid").source == "invalid language setting");
  const auto journal = dir / "Journal.123.log";
  std::ofstream(journal) << R"({"event":"Fileheader","language":"Russian/RU"})" << "\n";
  CHECK(test(L"").code == "ru-RU");
  fs::last_write_time(journal, started - std::chrono::seconds(1));
  CHECK(test(L"auto").source == "fallback");
  std::ofstream(journal) << R"({"event":"Fileheader","language":"English/UK"})" << "\n";
  CHECK(fs::create_directory(dir / "mods"));
  const auto chinese = dir / "mods/edchs.mod";
  std::ofstream(chinese) << "fixture";
  CHECK(test(L"auto").code == "en-GB");
  const auto host = dir / "edmodlib.log";
  std::ofstream(host) << "[EDModHost] Log started\n[edchs][INF] zh_CN.json\n"
                         "[edchs][INF] EDChsMod initialized successfully\n";
  CHECK(test(L"auto", L"English/UK").code == "zh-CN");
  CHECK(test(L"es-ES").code == "es-ES");
  fs::last_write_time(host, started - std::chrono::seconds(1));
  CHECK(test(L"auto").code == "en-GB");
  std::ofstream(host, std::ios::app) << "[EDModHost] Log started\n";
  CHECK(test(L"auto").code == "en-GB");
  for (auto &path : {journal, host, chinese, dir / "mods", dir}) CHECK(fs::remove(path));
  std::cout << "PASS manual, launcher, current Journal, EDChs, stale logs and fallback\n";
}

int wmain(int argc, wchar_t **argv) try {
  CHECK(argc == 5);
  test_selection();
  static_assert(std::size(panel_languages) == 7);
  const fs::path root(argv[3]);
  for (auto panel : {&cockpit_recipe, &market_recipe, &radio_recipe}) {
    const auto &base = *panel;
    const bool market = panel == &market_recipe, radio = panel == &radio_recipe;
    const auto stock = read_movie(argv[radio ? 4 : market ? 2 : 1]);
    CHECK(stock.size() == base.stock_size && digest_matches(stock.data(), static_cast<ULONG>(stock.size()), base.stock_sha));
    CHECK(&recipe_for(base, "invalid") == &base);
    for (auto code : panel_languages) {
      CHECK(lang::resolve(std::wstring(code.begin(), code.end()), {}, {}, {}, {}).code == code);
      const auto &recipe = recipe_for(base, code);
      const auto directory = code == "en-GB" ? root : root / std::string(code);
      auto reference = read_movie(radio ? root / "locales" / std::string(code) / "radio/_radio.cfx"
                                        : directory / (market ? "EDUI-Plus_market.cfx" : "EDUI-Plus_cockpit.cfx"));
      Bytes rebuilt;
      auto start = GetTickCount64();
      CHECK(reconstruct_panel(stock, recipe, rebuilt));
      auto elapsed = GetTickCount64() - start;
      CHECK(rebuilt.size() <= base.stock_size);
      Bytes expected(recipe.target_length), actual(recipe.target_length);
      CHECK(unpack(reference, expected) && unpack(rebuilt, actual) && expected == actual);
      std::cout << "PASS " << code << (radio ? " radio " : market ? " market " : " navigation ") << rebuilt.size()
                << " bytes, " << base.stock_size - rebuilt.size() << " spare, " << elapsed << " ms\n";
    }
  }
  return 0;
} catch (std::exception const &error) {
  std::cerr << "FAILED " << error.what() << "\n";
  return 1;
}
