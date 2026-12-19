#pragma once
// Included with PanelRecipe in the internal resource implementation.
#include "localized_deltas.h"

static_assert(std::size(panel_languages) == std::size(panel_locales));
static_assert(std::size(panel_languages) == std::size(market_locales));
static_assert(std::size(panel_languages) == std::size(radio_locales));

PanelRecipe const &recipe_for(PanelRecipe const &base, std::string_view code) noexcept {
  for (size_t i = 0; i < std::size(panel_languages); ++i) {
    if (panel_languages[i] == code) {
      if (&base == &radio_recipe) return radio_locales[i];
      return &base == &market_recipe ? market_locales[i] : panel_locales[i];
    }
  }
  return base;
}

PanelRecipe const &localized_recipe(PanelRecipe const &base) noexcept {
  return recipe_for(base, localization::current());
}
