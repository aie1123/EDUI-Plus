#include "navigation_panel.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace edui_plus::navigation {
namespace {

struct Surface {
  std::span<const std::uint8_t> rgba;
  int width, height;
  unsigned pitch;

  const std::uint8_t *at(int x, int y) const {
    return rgba.data() + static_cast<std::size_t>(y) * pitch + x * 4;
  }

  bool bright(int x, int y) const {
    auto p = at(x, y);
    return p[0] >= 155 && p[1] >= 52 && p[1] < 193 && p[2] < 55;
  }

  // Use the normal threshold to find candidates, then measure at half the local fill.
  bool filled(int x, int y) const { return at(x, y)[3] >= 106; }

  // Find long horizontal rules even when the surface contains empty margins.
  Rect divider(int start) const {
    int mid = width / 2;
    for (int y = start; y < height; ++y) {
      if (!bright(mid, y) || !bright(width / 3, y) || !bright(width * 2 / 3, y)) continue;
      int end = y + 1;
      while (end < height && bright(mid, end)) ++end;
      // Anti-aliased ends are shorter in the first and last rows.
      int row = (y + end) / 2;
      int left = mid, right = mid + 1;
      while (left > 0 && bright(left - 1, row)) --left;
      while (right < width && bright(right, row)) ++right;
      if (right - left >= width / 2 && end - y <= height / 60)
        return {left, y, right - left, end - y};
      y = end - 1;
    }
    return {};
  }

  // Probe both edges of the selected tab, clear of the text.
  int tab_height(Rect rule, int offset) const {
    int x = rule.x + rule.width * offset / 100;
    auto lit = [&](int y) { return bright(x, y) && bright(x + rule.width * 19 / 100, y); };
    int end = rule.y;
    while (end > 0 && !lit(end - 1)) --end;
    int top = end;
    while (top > 0 && lit(top - 1)) --top;
    int h = end - top;
    return h >= 10 && rule.y - end < h / 2 ? h : 0;
  }

  // Walk down the left edge of the rail, then across each button above its icon.
  // Short runs are labels. Reject incomplete or ambiguous rails.
  std::array<Rect, 3> buttons(Rect rule, int tab) const {
    std::array<Rect, 3> rail{};
    int x = rule.x + rule.width / 100;
    std::size_t count = 0;
    for (int y = rule.bottom(); y < height;) {
      if (!filled(x, y)) { ++y; continue; }
      int top = y;
      while (y < height && filled(x, y)) ++y;
      int h = y - top;
      if (h < tab) continue;
      if (h > tab * 5 / 2 || count == rail.size() || y == height) return {};
      int row = top + h / 10;
      auto inside = [&](int u, int v) { return 2 * at(u, v)[3] >= at(x, row)[3]; };
      int bottom = y;
      while (top < row && !inside(x, top)) ++top;
      while (bottom > row && !inside(x, bottom - 1)) --bottom;
      int left = x, right = x + 1;
      while (left > 0 && inside(left - 1, row)) --left;
      while (right < width && inside(right, row)) ++right;
      if (right - left < rule.width / 16 || right - left > rule.width / 8) return {};
      rail[count++] = {left, top, right - left, bottom - top};
    }
    if (count != rail.size()) return {};
    for (auto const &r : rail) {
      if (std::abs(r.x - rail[0].x) > r.width / 20 ||
          std::abs(r.width - rail[0].width) > r.width / 20 ||
          std::abs(r.height - rail[0].height) > r.height / 12) return {};
    }
    return rail;
  }

  PanelState filter_state(Rect r) const {
    auto lit = [&](int u, int v) {
      return bright(r.x + r.width * u / 100, r.y + r.height * v / 100);
    };
    bool focus = lit(10, 50);
    // SET FILTERS has three bullets and bars, with a gap in each row.
    for (int v : {31, 49, 68}) {
      if (lit(33, v) == focus || lit(55, v) == focus || lit(65, v) == focus ||
          lit(39, v) != focus || lit(90, v) != focus) return PanelState::unknown;
    }
    for (int v : {15, 40, 59, 85}) {
      if (lit(55, v) != focus) return PanelState::unknown;
    }
    return focus ? PanelState::filters_focused : PanelState::navigation;
  }

  Rect label(Rect r, int start) const {
    int x0 = r.right(), x1 = r.x, y0 = r.y, y1 = start;
    for (int y = start; y < r.y - r.height / 12; ++y) {
      for (int x = r.x; x < r.right(); ++x) {
        if (!filled(x, y)) continue;
        x0 = std::min(x0, x);
        x1 = std::max(x1, x + 1);
        y0 = std::min(y0, y);
        y1 = std::max(y1, y + 1);
      }
    }
    if (x1 - x0 < r.width / 4 || y1 - y0 < r.height / 12 || y1 - y0 > r.height / 3) return {};
    return {x0, y0, x1 - x0, y1 - y0};
  }
};

} // namespace

PanelLayout inspect_panel(std::span<const std::uint8_t> rgba, unsigned width,
                          unsigned height, unsigned pitch) noexcept {
  // D3D11 texture bounds. Reject invalid readbacks before walking any rows.
  if (width < 128 || height < 120 || width > 16384 || height > 16384 ||
      pitch < width * 4 || rgba.size() < std::uint64_t(height - 1) * pitch + width * 4) return {};

  Surface s{rgba, static_cast<int>(width), static_cast<int>(height), pitch};
  auto header = s.divider(0);
  if (!header.width) return {};
  int nav = s.tab_height(header, 6);
  int transactions = s.tab_height(header, 29);
  if (bool(nav) == bool(transactions)) return {};
  if (transactions) return {PanelState::transactions};

  auto rule = s.divider(header.bottom());
  if (std::abs(rule.right() - header.right()) > header.width / 40 ||
      std::abs(rule.width - header.width) > header.width / 20 ||
      rule.y - header.y < nav || rule.y - header.y > nav * 4) return {};

  auto [filters, galaxy, system] = s.buttons(rule, nav);
  if (!filters.width) return {};
  // Use the matching edges of the other two controls to suppress a one-texel
  // rounding change when the game's focus fill becomes fully opaque.
  if (galaxy.x == system.x && std::abs(filters.x - galaxy.x) <= 1) filters.x = galaxy.x;
  if (galaxy.width == system.width && std::abs(filters.width - galaxy.width) <= 1)
    filters.width = galaxy.width;
  auto state = s.filter_state(filters);
  if (state == PanelState::unknown) return {};
  auto label = s.label(filters, rule.bottom());
  int step = system.y - galaxy.y;
  auto search = filters.below(step);
  auto caption = label.below(step);
  if (!label.width || caption.y <= filters.bottom() || search.bottom() >= galaxy.y - step / 2)
    return {};
  for (int y = caption.y; y < search.bottom(); ++y) {
    for (int x = search.x; x < search.right(); ++x) {
      if (s.at(x, y)[3] > 8) return {};
    }
  }
  return {state, filters, search, caption};
}

} // namespace edui_plus::navigation
