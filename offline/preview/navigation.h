#pragma once

#include <istream>
#include <string>
#include <vector>

namespace edui_plus::navigation {

struct Location {
  std::wstring name;
  std::wstring kind;
};

struct Snapshot {
  std::wstring system;
  std::vector<Location> locations;
};

// Read one Journal session on a WinRT-initialized worker, away from the render thread.
Snapshot read_journal(std::istream &journal);

} // namespace edui_plus::navigation
