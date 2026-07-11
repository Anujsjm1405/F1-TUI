#pragma once

#include <ftxui/dom/elements.hpp>

namespace f1dash::ui {

// Centered modal listing every key binding, grouped by context (from
// keymap::help_groups()). Pure render; open/close state lives in MainComponent.
[[nodiscard]] ftxui::Element help_overlay();

}  // namespace f1dash::ui
