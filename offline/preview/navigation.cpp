#include "navigation.h"

#include <windows.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>

#include <algorithm>
#include <map>
#include <string_view>

namespace edui_plus::navigation {
namespace {

using winrt::Windows::Data::Json::JsonObject;

std::wstring field(JsonObject const &record, wchar_t const *key) {
  return std::wstring(record.GetNamedString(key, L""));
}

void add(Snapshot &system, std::wstring name, std::wstring kind) {
  if (name.empty() || name.front() == L'$') return;
  auto same_name = [&](Location const &item) {
    return CompareStringOrdinal(item.name.c_str(), -1, name.c_str(), -1, TRUE) == CSTR_EQUAL;
  };
  if (std::none_of(system.locations.begin(), system.locations.end(), same_name)) {
    system.locations.push_back({std::move(name), std::move(kind)});
  }
}

void read_event(Snapshot &system, JsonObject const &record, std::wstring_view event) {
  if (event == L"Location" || event == L"FSDJump" || event == L"CarrierJump") {
    system.system = field(record, L"StarSystem");
    add(system, field(record, L"Body"), field(record, L"BodyType"));
  }
  if (event == L"Docked" || event == L"Location" || event == L"CarrierJump") {
    add(system, field(record, L"StationName"), L"Station");
  } else if (event == L"Scan" || event == L"ApproachBody") {
    auto name = field(record, L"BodyName");
    if (name.empty()) name = field(record, L"Body");
    add(system, std::move(name), record.HasKey(L"StarType") ? L"Star" : L"Body");
  } else if (event == L"ApproachSettlement") {
    add(system, field(record, L"Name"), L"Settlement");
  } else if (event == L"FSSSignalDiscovered" && !record.HasKey(L"TimeRemaining")) {
    auto name = field(record, L"SignalName_Localised");
    if (name.empty()) name = field(record, L"SignalName");
    auto kind = field(record, L"SignalType");
    if (kind.starts_with(L"Station")) kind = L"Station";
    if (kind == L"FleetCarrier") kind = L"Carrier";
    if (kind == L"ResourceExtraction") kind = L"RES";
    if (kind.empty()) kind = L"Signal";
    add(system, std::move(name), std::move(kind));
  }
}

} // namespace

Snapshot read_journal(std::istream &journal) {
  // Destination signals can precede FSDJump. Only a location event changes the active system.
  std::map<std::string, Snapshot> systems;
  std::string active;
  std::string line;
  while (std::getline(journal, line)) {
    // Keep the numeric address as text to avoid rounding a 64-bit identifier through JSON doubles.
    constexpr std::string_view key = "\"SystemAddress\"";
    auto pos = line.find(key);
    if (pos == std::string::npos) continue;
    pos = line.find(':', pos + key.size());
    if (pos == std::string::npos) continue;
    pos = line.find_first_not_of(" \t", pos + 1);
    if (pos == std::string::npos) continue;
    auto end = line.find_first_not_of("0123456789", pos);
    if (end == pos) continue;
    auto address = line.substr(pos, end - pos);
    try {
      JsonObject record{nullptr};
      if (!JsonObject::TryParse(winrt::to_hstring(line), record) || !record.HasKey(L"SystemAddress")) continue;
      auto event = field(record, L"event");
      auto &system = systems[address];
      read_event(system, record, event);
      if ((event == L"Location" || event == L"FSDJump" || event == L"CarrierJump") && !system.system.empty()) {
        active = address;
      }
    } catch (winrt::hresult_error const &) {
      // A Journal can be read while the last record is still being written.
      continue;
    }
  }
  if (active.empty()) return {};
  return std::move(systems.at(active));
}

} // namespace edui_plus::navigation
