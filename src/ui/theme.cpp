#include "ui/theme.h"

#include <algorithm>
#include <cctype>

namespace f1dash::ui::theme {
namespace {

std::string upper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

}  // namespace

ftxui::Color team_color(const std::string& hex) {
    if (hex.size() != 6U) {
        return ftxui::Color::RGB(90, 115, 140);
    }
    try {
        const auto red = std::stoi(hex.substr(0, 2), nullptr, 16);
        const auto green = std::stoi(hex.substr(2, 2), nullptr, 16);
        const auto blue = std::stoi(hex.substr(4, 2), nullptr, 16);
        return ftxui::Color::RGB(red, green, blue);
    } catch (...) {
        return ftxui::Color::RGB(90, 115, 140);
    }
}

ftxui::Color tyre_color(const std::optional<std::string>& compound) {
    if (!compound.has_value()) {
        return ftxui::Color::GrayLight;
    }
    const auto c = upper(*compound);
    if (c == "SOFT") return ftxui::Color::Red;
    if (c == "MEDIUM") return ftxui::Color::Yellow;
    if (c == "HARD") return ftxui::Color::White;
    if (c == "INTERMEDIATE") return ftxui::Color::Green;
    if (c == "WET") return ftxui::Color::Blue;
    return ftxui::Color::GrayLight;
}

std::string tyre_label(const std::optional<std::string>& compound) {
    if (!compound.has_value() || compound->empty()) {
        return "--";
    }
    const auto c = upper(*compound);
    if (c == "SOFT") return "SOFT";
    if (c == "MEDIUM") return "MED";
    if (c == "HARD") return "HARD";
    if (c == "INTERMEDIATE") return "INT";
    if (c == "WET") return "WET";
    return c.substr(0, 4);
}

}  // namespace f1dash::ui::theme
