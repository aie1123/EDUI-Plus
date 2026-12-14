#include "navigation_panel.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

// Replay edworld's raw RGBA8 checkpoints. Dimensions and actual row pitch are in each filename.
int wmain(int argc, wchar_t **argv) {
  if (argc < 2) return 2;
  for (int i = 1; i < argc; ++i) {
    std::filesystem::path file(argv[i]);
    auto name = file.filename().string();
    auto size_pos = name.find('_', name.find("_c") + 2);
    unsigned width{}, height{}, format{}, pitch{};
    if (size_pos == std::string::npos ||
        sscanf_s(name.c_str() + size_pos, "_%ux%u_f%u_pitch%u.raw", &width, &height, &format, &pitch) != 4 ||
        (format != 27 && format != 28) || height == 0 || pitch == 0 ||
        static_cast<std::uint64_t>(height) * pitch > 128u * 1024u * 1024u) {
      std::cerr << "Unsupported checkpoint: " << name << '\n';
      return 1;
    }
    std::ifstream stream(file, std::ios::binary);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(height) * pitch);
    if (!stream.read(reinterpret_cast<char *>(pixels.data()), pixels.size())) return 1;
    using namespace edui_plus::navigation;
    std::cout << name << "  ";
    auto layout = inspect_panel(pixels, width, height, pitch);
    switch (layout.state) {
      case PanelState::navigation: std::cout << "Navigation"; break;
      case PanelState::filters_focused: std::cout << "Navigation / Set Filters focused"; break;
      case PanelState::transactions: std::cout << "Transactions"; break;
      default: std::cout << "Unknown"; break;
    }
    if (layout.search.width) {
      auto bounds = [](Rect r) {
        std::cout << r.x << ',' << r.y << ',' << r.width << ',' << r.height;
      };
      std::cout << " filters=";
      bounds(layout.filters);
      std::cout << " search=";
      bounds(layout.search);
      std::cout << " label=";
      bounds(layout.search_label);
    }
    std::cout << '\n';
  }
}
