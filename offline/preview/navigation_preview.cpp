#include "navigation.h"

#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>

#include <filesystem>
#include <fstream>
#include <iostream>

using namespace winrt::Windows::Data::Json;

std::string snapshot_json(edui_plus::navigation::Snapshot const &snapshot) {
  JsonObject json;
  json.SetNamedValue(L"system", JsonValue::CreateStringValue(snapshot.system));
  JsonArray items;
  for (auto const &location : snapshot.locations) {
    JsonObject item;
    item.SetNamedValue(L"name", JsonValue::CreateStringValue(location.name));
    item.SetNamedValue(L"kind", JsonValue::CreateStringValue(location.kind));
    items.Append(item);
  }
  json.SetNamedValue(L"locations", items);
  std::string result;
  for (char c : winrt::to_string(json.Stringify())) {
    if (c == '<') result += "\\u003c";
    else result += c;
  }
  return result;
}

int wmain(int argc, wchar_t **argv) {
  if (argc != 2) {
    std::cerr << "Run navigation_preview.exe <Journal.log> from the project directory.\n";
    return 2;
  }
  winrt::init_apartment();
  std::ifstream journal{std::filesystem::path(argv[1])};
  auto snapshot = edui_plus::navigation::read_journal(journal);
  if (snapshot.system.empty() || journal.bad()) {
    std::cerr << "Cannot read a current system from this Journal.\n";
    return 1;
  }
  std::ifstream source("offline/preview/navigation-search-mockup-v2.html", std::ios::binary);
  std::string html(std::istreambuf_iterator<char>{source}, {});
  constexpr std::string_view marker = "<!-- journal-snapshot -->";
  auto pos = html.find(marker);
  if (pos == std::string::npos) {
    std::cerr << "Cannot find the navigation template or its snapshot marker.\n";
    return 1;
  }
  html.replace(pos, marker.size(), "<script type=\"application/json\" id=\"journal\">" +
                                   snapshot_json(snapshot) + "</script>");
  std::ofstream output("build/navigation-preview.html", std::ios::binary);
  output << html;
  output.close();
  if (!output) return 1;
  std::cout << winrt::to_string(snapshot.system) << " / " << snapshot.locations.size()
            << " locations in build/navigation-preview.html\n";
}
