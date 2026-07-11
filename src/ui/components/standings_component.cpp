#include "ui/components/standings_component.h"

#include "ui/theme.h"

#include <algorithm>
#include <fmt/format.h>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>

#include <string>
#include <utility>

namespace f1dash::ui {

StandingsComponent::StandingsComponent(std::function<const core::AppSnapshot&()> snapshot)
    : snapshot_{std::move(snapshot)} {}

ftxui::Element StandingsComponent::Render() {
    using namespace ftxui;

    const auto& snapshot = snapshot_();

    if (!snapshot.standings_ready) {
        return vbox({
                   filler(),
                   text("Computing season standings from race results…") | color(Color::Cyan) | center,
                   text("(aggregating in the background)") | color(Color::GrayDark) | center,
                   filler(),
               }) |
               flex;
    }

    if (driver_box_.y_max > driver_box_.y_min) {
        driver_visible_ = std::max(1, (driver_box_.y_max - driver_box_.y_min + 1) - 4);
    }
    if (constructor_box_.y_max > constructor_box_.y_min) {
        constructor_visible_ = std::max(1, (constructor_box_.y_max - constructor_box_.y_min + 1) - 4);
    }

    const int dcount = static_cast<int>(snapshot.driver_standings.size());
    driver_scroll_ = std::clamp(driver_scroll_, 0, std::max(0, dcount - driver_visible_));
    Elements ds_rows;
    ds_rows.push_back(hbox({
        text("POS") | size(WIDTH, EQUAL, 6) | bold | color(Color::Cyan),
        text("DRIVER") | size(WIDTH, EQUAL, 22) | bold | color(Color::Cyan),
        text("TEAM") | size(WIDTH, EQUAL, 20) | bold | color(Color::Cyan),
        text("PTS") | size(WIDTH, EQUAL, 8) | bold | color(Color::Cyan),
    }));
    ds_rows.push_back(separator());
    if (snapshot.driver_standings.empty()) {
        ds_rows.push_back(text("No results available") | color(Color::GrayDark));
    } else {
        const int shown = std::max(0, std::min(dcount - driver_scroll_, driver_visible_));
        for (int i = 0; i < shown; ++i) {
            const auto& item = snapshot.driver_standings[static_cast<std::size_t>(driver_scroll_ + i)];
            const auto tc = theme::team_color(item.team_colour);
            ds_rows.push_back(hbox({
                text(fmt::format("P{}", item.position)) | size(WIDTH, EQUAL, 6),
                text(item.driver_name) | size(WIDTH, EQUAL, 22) | color(tc),
                text(item.team_name) | size(WIDTH, EQUAL, 20) | color(tc),
                text(std::to_string(item.points)) | size(WIDTH, EQUAL, 8) | bold,
            }));
        }
    }
    const bool dmore = driver_scroll_ + driver_visible_ < dcount;

    const int ccount = static_cast<int>(snapshot.constructor_standings.size());
    constructor_scroll_ = std::clamp(constructor_scroll_, 0, std::max(0, ccount - constructor_visible_));
    Elements cs_rows;
    cs_rows.push_back(hbox({
        text("POS") | size(WIDTH, EQUAL, 6) | bold | color(Color::Cyan),
        text("CONSTRUCTOR") | size(WIDTH, EQUAL, 26) | bold | color(Color::Cyan),
        text("PTS") | size(WIDTH, EQUAL, 8) | bold | color(Color::Cyan),
    }));
    cs_rows.push_back(separator());
    if (snapshot.constructor_standings.empty()) {
        cs_rows.push_back(text("No results available") | color(Color::GrayDark));
    } else {
        const int shown = std::max(0, std::min(ccount - constructor_scroll_, constructor_visible_));
        for (int i = 0; i < shown; ++i) {
            const auto& item = snapshot.constructor_standings[static_cast<std::size_t>(constructor_scroll_ + i)];
            const auto tc = theme::team_color(item.team_colour);
            cs_rows.push_back(hbox({
                text(fmt::format("P{}", item.position)) | size(WIDTH, EQUAL, 6),
                text(item.team_name) | size(WIDTH, EQUAL, 26) | color(tc),
                text(std::to_string(item.points)) | size(WIDTH, EQUAL, 8) | bold,
            }));
        }
    }
    const bool cmore = constructor_scroll_ + constructor_visible_ < ccount;

    auto left = window(text(fmt::format(" DRIVERS STANDINGS {}", dmore ? " ▼" : "")) | bold | color(Color::Cyan),
                       vbox(std::move(ds_rows))) |
                flex_grow | reflect(driver_box_);
    auto right = window(text(fmt::format(" CONSTRUCTORS STANDINGS {}", cmore ? " ▼" : "")) | bold | color(Color::Cyan),
                        vbox(std::move(cs_rows))) |
                 flex_grow | reflect(constructor_box_);

    return hbox({left | flex_grow, right | flex_grow}) | flex;
}

bool StandingsComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    const auto& snapshot = snapshot_();
    const int dcount = static_cast<int>(snapshot.driver_standings.size());
    const int ccount = static_cast<int>(snapshot.constructor_standings.size());

    if (event.is_mouse()) {
        const auto& mouse = event.mouse();
        const int dir = mouse.button == Mouse::WheelUp ? -1 : (mouse.button == Mouse::WheelDown ? 1 : 0);
        if (dir == 0) {
            return false;
        }
        if (constructor_box_.Contain(mouse.x, mouse.y)) {
            constructor_scroll_ = std::clamp(constructor_scroll_ + dir, 0, std::max(0, ccount - constructor_visible_));
            return true;
        }
        if (driver_box_.Contain(mouse.x, mouse.y)) {
            driver_scroll_ = std::clamp(driver_scroll_ + dir, 0, std::max(0, dcount - driver_visible_));
            return true;
        }
        return false;
    }

    if (event == Event::PageDown) {
        driver_scroll_ = std::clamp(driver_scroll_ + driver_visible_, 0, std::max(0, dcount - driver_visible_));
        return true;
    }
    if (event == Event::PageUp) {
        driver_scroll_ = std::clamp(driver_scroll_ - driver_visible_, 0, std::max(0, dcount - driver_visible_));
        return true;
    }
    return false;
}

}  // namespace f1dash::ui
