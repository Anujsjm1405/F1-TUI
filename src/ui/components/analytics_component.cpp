#include "ui/components/analytics_component.h"

#include "models/time_utils.h"
#include "ui/theme.h"

#include <algorithm>
#include <cmath>
#include <fmt/format.h>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/canvas.hpp>
#include <ftxui/dom/elements.hpp>

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace f1dash::ui {

AnalyticsComponent::AnalyticsComponent(std::function<const core::AppSnapshot&()> snapshot,
                                       std::function<std::vector<models::Lap>()> driver_laps,
                                       std::function<int()> selected_driver_number)
    : snapshot_{std::move(snapshot)},
      driver_laps_{std::move(driver_laps)},
      selected_driver_number_{std::move(selected_driver_number)} {}

ftxui::Element AnalyticsComponent::Render() {
    using namespace ftxui;

    const auto& snapshot = snapshot_();
    const auto laps = driver_laps_();

    // Reset the lap-history view when the selected driver changes.
    const int driver = selected_driver_number_();
    if (driver != last_driver_) {
        last_driver_ = driver;
        lap_scroll_ = 0;
    }

    // Viewport heights from last frame's boxes (border + header + separator = 4).
    if (lap_box_.y_max > lap_box_.y_min) {
        lap_visible_ = std::max(1, (lap_box_.y_max - lap_box_.y_min + 1) - 4);
    }
    if (pit_box_.y_max > pit_box_.y_min) {
        pit_visible_ = std::max(1, (pit_box_.y_max - pit_box_.y_min + 1) - 4);
    }

    // Lap history (scrollable).
    const int lap_count = static_cast<int>(laps.size());
    lap_scroll_ = std::clamp(lap_scroll_, 0, std::max(0, lap_count - lap_visible_));
    Elements lap_rows;
    lap_rows.push_back(hbox({
        text("LAP") | size(WIDTH, EQUAL, 6) | bold | color(Color::Cyan),
        text("LAP TIME") | size(WIDTH, EQUAL, 12) | bold | color(Color::Cyan),
        text("S1") | size(WIDTH, EQUAL, 10) | bold | color(Color::Cyan),
        text("S2") | size(WIDTH, EQUAL, 10) | bold | color(Color::Cyan),
        text("S3") | size(WIDTH, EQUAL, 10) | bold | color(Color::Cyan),
    }));
    lap_rows.push_back(separator());
    if (laps.empty()) {
        lap_rows.push_back(text("No lap data for this driver") | color(Color::GrayDark));
    } else {
        const int shown = std::max(0, std::min(lap_count - lap_scroll_, lap_visible_));
        for (int i = 0; i < shown; ++i) {
            const auto& lap = laps[static_cast<std::size_t>(lap_scroll_ + i)];
            lap_rows.push_back(hbox({
                text(lap.lap_number.has_value() ? std::to_string(*lap.lap_number) : "--") | size(WIDTH, EQUAL, 6),
                text(models::format_seconds(lap.lap_duration_seconds)) | size(WIDTH, EQUAL, 12),
                text(models::format_seconds(lap.sector_1_seconds)) | size(WIDTH, EQUAL, 10),
                text(models::format_seconds(lap.sector_2_seconds)) | size(WIDTH, EQUAL, 10),
                text(models::format_seconds(lap.sector_3_seconds)) | size(WIDTH, EQUAL, 10),
            }));
        }
    }
    const bool lap_more = lap_scroll_ + lap_visible_ < lap_count;
    auto lap_title = text(fmt::format(" LAP HISTORY (Selected Driver){}", lap_more ? "  ▼" : "")) |
                     bold | color(Color::Cyan);

    // Pit stop log (scrollable).
    const int pit_count = static_cast<int>(snapshot.pit_stops.size());
    pit_scroll_ = std::clamp(pit_scroll_, 0, std::max(0, pit_count - pit_visible_));
    Elements pit_rows;
    pit_rows.push_back(hbox({
        text("LAP") | size(WIDTH, EQUAL, 6) | bold | color(Color::Cyan),
        text("DRIVER") | size(WIDTH, EQUAL, 8) | bold | color(Color::Cyan),
        text("STOP") | size(WIDTH, EQUAL, 10) | bold | color(Color::Cyan),
        text("LANE") | size(WIDTH, EQUAL, 10) | bold | color(Color::Cyan),
    }));
    pit_rows.push_back(separator());
    if (snapshot.pit_stops.empty()) {
        pit_rows.push_back(text("No pit stops recorded") | color(Color::GrayDark));
    } else {
        const int shown = std::max(0, std::min(pit_count - pit_scroll_, pit_visible_));
        for (int i = 0; i < shown; ++i) {
            const auto& pit = snapshot.pit_stops[static_cast<std::size_t>(pit_scroll_ + i)];
            pit_rows.push_back(hbox({
                text(pit.lap_number.has_value() ? std::to_string(*pit.lap_number) : "--") | size(WIDTH, EQUAL, 6),
                text(pit.driver_acronym) | size(WIDTH, EQUAL, 8),
                text(pit.stop_duration.has_value() ? fmt::format("{:.2f}s", *pit.stop_duration) : "--") | size(WIDTH, EQUAL, 10),
                text(pit.lane_duration.has_value() ? fmt::format("{:.2f}s", *pit.lane_duration) : "--") | size(WIDTH, EQUAL, 10),
            }));
        }
    }
    const bool pit_more = pit_scroll_ + pit_visible_ < pit_count;
    auto pit_title = text(fmt::format(" PIT STOP LOG{}", pit_more ? "  ▼" : "")) | bold | color(Color::Cyan);

    // Circuit map sized to its panel (braille canvas: 2x4 dots per cell),
    // preserving the track's aspect ratio.
    int canvas_w = 120;
    int canvas_h = 60;
    if (map_box_.x_max > map_box_.x_min && map_box_.y_max > map_box_.y_min) {
        canvas_w = std::max(20, (map_box_.x_max - map_box_.x_min - 2) * 2);
        canvas_h = std::max(20, (map_box_.y_max - map_box_.y_min - 4) * 4);
    }
    auto map_canvas = Canvas(canvas_w, canvas_h);
    const auto& coords = snapshot.track_coordinates;
    if (!coords.empty()) {
        float min_x = coords[0].first, max_x = min_x, min_y = coords[0].second, max_y = min_y;
        for (const auto& p : coords) {
            min_x = std::min(min_x, p.first);
            max_x = std::max(max_x, p.first);
            min_y = std::min(min_y, p.second);
            max_y = std::max(max_y, p.second);
        }
        const float range_x = max_x - min_x;
        const float range_y = max_y - min_y;
        if (range_x > 0.0f && range_y > 0.0f) {
            const float margin = 4.0f;
            const float usable_w = static_cast<float>(canvas_w) - 2 * margin;
            const float usable_h = static_cast<float>(canvas_h) - 2 * margin;
            const float scale = std::min(usable_w / range_x, usable_h / range_y);
            const float off_x = margin + (usable_w - range_x * scale) / 2.0f;
            const float off_y = margin + (usable_h - range_y * scale) / 2.0f;
            auto to_canvas = [&](float x, float y) -> std::pair<int, int> {
                const int cx = static_cast<int>(off_x + (x - min_x) * scale);
                const int cy = static_cast<int>(off_y + (max_y - y) * scale);  // invert Y
                return {cx, cy};
            };
            for (std::size_t i = 1; i < coords.size(); ++i) {
                auto [x1, y1] = to_canvas(coords[i - 1].first, coords[i - 1].second);
                auto [x2, y2] = to_canvas(coords[i].first, coords[i].second);
                map_canvas.DrawPointLine(x1, y1, x2, y2, Color::Cyan);
            }
            auto [x1, y1] = to_canvas(coords.back().first, coords.back().second);
            auto [x2, y2] = to_canvas(coords.front().first, coords.front().second);
            map_canvas.DrawPointLine(x1, y1, x2, y2, Color::Cyan);

            // Live car dots (empty for historical/idle sessions): team-colored,
            // with the selected driver ringed in white.
            const int selected = selected_driver_number_();
            std::map<int, std::string> colour_by_driver;
            for (const auto& d : snapshot.leaderboard) {
                colour_by_driver[d.driver_number] = d.team_colour;
            }
            for (const auto& [driver, xy] : snapshot.car_positions) {
                auto [cx, cy] = to_canvas(xy.first, xy.second);
                const auto colour = theme::team_color(colour_by_driver.count(driver) ? colour_by_driver[driver]
                                                                                     : std::string{});
                if (driver == selected) {
                    map_canvas.DrawPointCircle(cx, cy, 2, Color::White);
                    map_canvas.DrawBlock(cx, cy, true, colour);
                } else {
                    map_canvas.DrawBlock(cx, cy, true, colour);
                }
            }
        }
    }

    auto left_side = vbox({
        window(lap_title, vbox(std::move(lap_rows))) | flex_grow | reflect(lap_box_),
        window(pit_title, vbox(std::move(pit_rows))) | size(HEIGHT, EQUAL, 12) | reflect(pit_box_),
    });

    auto right_side = window(text(" CIRCUIT MAP") | bold | color(Color::Cyan),
                             vbox({
                                 canvas(std::move(map_canvas)) | center | flex,
                                 text(coords.empty() ? "  (no track data)" : "  (sampled location telemetry)") |
                                     color(Color::GrayDark) | center,
                             })) |
                      flex_grow | reflect(map_box_);

    return hbox({
        left_side | size(WIDTH, EQUAL, 52),
        right_side | flex_grow,
    }) | flex;
}

bool AnalyticsComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    const int lap_count = static_cast<int>(driver_laps_().size());
    const int pit_count = static_cast<int>(snapshot_().pit_stops.size());

    if (event.is_mouse()) {
        const auto& mouse = event.mouse();
        const int dir = mouse.button == Mouse::WheelUp ? -1 : (mouse.button == Mouse::WheelDown ? 1 : 0);
        if (dir == 0) {
            return false;
        }
        if (pit_box_.Contain(mouse.x, mouse.y)) {
            pit_scroll_ = std::clamp(pit_scroll_ + dir, 0, std::max(0, pit_count - pit_visible_));
            return true;
        }
        if (lap_box_.Contain(mouse.x, mouse.y)) {
            lap_scroll_ = std::clamp(lap_scroll_ + dir, 0, std::max(0, lap_count - lap_visible_));
            return true;
        }
        return false;
    }

    if (event == Event::PageDown) {
        lap_scroll_ = std::clamp(lap_scroll_ + lap_visible_, 0, std::max(0, lap_count - lap_visible_));
        return true;
    }
    if (event == Event::PageUp) {
        lap_scroll_ = std::clamp(lap_scroll_ - lap_visible_, 0, std::max(0, lap_count - lap_visible_));
        return true;
    }
    return false;
}

}  // namespace f1dash::ui
