#pragma once

#include <ftxui/screen/color.hpp>

#include <optional>
#include <string>

namespace f1dash::ui::theme {

// Shared F1 color scheme. Used by the leaderboard and reused by the standings
// tables and the circuit-map dots.

// Map an OpenF1 team_colour hex string ("1B2A48", no leading '#') to an RGB
// color. Falls back to a neutral slate for empty/malformed values.
[[nodiscard]] ftxui::Color team_color(const std::string& hex);

// Official tyre-compound colors: soft red, medium yellow, hard white,
// intermediate green, wet blue; neutral gray for unknown/absent.
[[nodiscard]] ftxui::Color tyre_color(const std::optional<std::string>& compound);

// Short label for a compound ("SOFT" -> "SOFT", "INTERMEDIATE" -> "INT", ...);
// "--" when absent.
[[nodiscard]] std::string tyre_label(const std::optional<std::string>& compound);

}  // namespace f1dash::ui::theme
