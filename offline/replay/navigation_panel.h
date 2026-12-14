#pragma once

#include <cstdint>
#include <span>

namespace edui_plus::navigation {

enum class PanelState { unknown, navigation, filters_focused, transactions };

// Rectangles are in the game's unprojected RGBA8 surface, with exclusive right/bottom edges.
struct Rect {
  int x{}, y{}, width{}, height{};
  int right() const { return x + width; }
  int bottom() const { return y + height; }
  Rect below(int step) const { return {x, y + step, width, height}; }
};

struct PanelLayout {
  PanelState state{};
  Rect filters{}, search{}, search_label{};
};

// Inspect a fresh frame before any additions. Empty search bounds mean no drawing or input.
PanelLayout inspect_panel(std::span<const std::uint8_t> rgba, unsigned width,
                          unsigned height, unsigned pitch) noexcept;

} // namespace edui_plus::navigation
