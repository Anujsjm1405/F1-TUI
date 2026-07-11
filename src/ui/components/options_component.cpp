#include "ui/components/options_component.h"

#include <algorithm>
#include <fmt/format.h>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>

#include <string>
#include <utility>

namespace f1dash::ui {
namespace {

// Rows in menu order. Row 0 is the interval; the rest are booleans addressed by
// a member pointer so activate() can flip them generically.
constexpr int k_row_count = 9;

bool* toggle_for(core::Config& c, int row) {
    switch (row) {
        case 1: return &c.show_weather;
        case 2: return &c.show_comparison;
        case 3: return &c.show_session_info;
        case 4: return &c.col_gap;
        case 5: return &c.col_interval;
        case 6: return &c.col_last_lap;
        case 7: return &c.col_best_lap;
        case 8: return &c.col_tyre;
        default: return nullptr;
    }
}

const char* label_for(int row) {
    switch (row) {
        case 1: return "Weather panel";
        case 2: return "Comparison panel";
        case 3: return "Session info panel";
        case 4: return "Column: Gap";
        case 5: return "Column: Interval";
        case 6: return "Column: Last lap";
        case 7: return "Column: Best lap";
        case 8: return "Column: Tyre";
        default: return "";
    }
}

}  // namespace

OptionsComponent::OptionsComponent(std::function<core::Config()> get_config,
                                   std::function<void(core::Config)> set_config,
                                   std::function<void()> on_close)
    : get_config_{std::move(get_config)}, set_config_{std::move(set_config)}, on_close_{std::move(on_close)} {}

void OptionsComponent::activate(int row, int direction) {
    core::Config config = get_config_();
    if (row == 0) {
        config.refresh_interval_seconds =
            std::clamp(config.refresh_interval_seconds + (direction == 0 ? 1 : direction), 1, 10);
    } else if (bool* flag = toggle_for(config, row); flag != nullptr) {
        *flag = (direction == 0) ? !*flag : (direction > 0);
    }
    set_config_(config);
}

ftxui::Element OptionsComponent::Render() {
    using namespace ftxui;

    const core::Config config = get_config_();
    row_boxes_.assign(k_row_count, Box{});

    const auto make_row = [&](int row, Element value) {
        auto label = text(std::string("  ") + (row == 0 ? "Refresh interval" : label_for(row)) + "  ");
        auto line = hbox({label | size(WIDTH, EQUAL, 24), value});
        if (row == cursor_) {
            line = line | inverted;
        }
        return line | reflect(row_boxes_[static_cast<std::size_t>(row)]);
    };

    const auto check = [](bool on) {
        return text(on ? "[x]" : "[ ]") | color(on ? Color::Green : Color::GrayDark);
    };

    Elements rows;
    rows.push_back(text("  OPTIONS  ") | bold | color(Color::Cyan) | center);
    rows.push_back(separator());
    rows.push_back(make_row(0, text(fmt::format("- {}s +", config.refresh_interval_seconds)) | color(Color::Yellow)));
    rows.push_back(text("  (faster is capped by the API budget)") | color(Color::GrayDark));
    rows.push_back(separator());
    rows.push_back(make_row(1, check(config.show_weather)));
    rows.push_back(make_row(2, check(config.show_comparison)));
    rows.push_back(make_row(3, check(config.show_session_info)));
    rows.push_back(separator());
    rows.push_back(make_row(4, check(config.col_gap)));
    rows.push_back(make_row(5, check(config.col_interval)));
    rows.push_back(make_row(6, check(config.col_last_lap)));
    rows.push_back(make_row(7, check(config.col_best_lap)));
    rows.push_back(make_row(8, check(config.col_tyre)));
    rows.push_back(separator());
    rows.push_back(text(" ↑↓ move · ←/→ or Space change · Esc close ") | color(Color::GrayLight) | center);

    return vbox(std::move(rows)) | borderDouble | color(Color::Cyan) | bgcolor(Color::RGB(12, 15, 21)) |
           clear_under | center | size(WIDTH, LESS_THAN, 50);
}

bool OptionsComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    if (event.is_mouse()) {
        const auto& mouse = event.mouse();
        if (mouse.button == Mouse::Left && mouse.motion == Mouse::Pressed) {
            for (int r = 0; r < k_row_count; ++r) {
                if (row_boxes_[static_cast<std::size_t>(r)].Contain(mouse.x, mouse.y)) {
                    cursor_ = r;
                    activate(r, 0);  // click toggles / bumps the interval
                    return true;
                }
            }
        }
        return false;
    }

    if (event == Event::ArrowDown) {
        cursor_ = std::min(cursor_ + 1, k_row_count - 1);
        return true;
    }
    if (event == Event::ArrowUp) {
        cursor_ = std::max(cursor_ - 1, 0);
        return true;
    }
    if (event == Event::ArrowRight) {
        activate(cursor_, +1);
        return true;
    }
    if (event == Event::ArrowLeft) {
        activate(cursor_, -1);
        return true;
    }
    if (event == Event::Character(' ') || event == Event::Return) {
        activate(cursor_, 0);
        return true;
    }
    if (event == Event::Escape) {
        on_close_();
        return true;
    }
    return true;  // modal: swallow everything else
}

}  // namespace f1dash::ui
