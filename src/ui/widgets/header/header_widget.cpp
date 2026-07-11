#include "ui/widgets/header/header_widget.h"

#include <fmt/chrono.h>
#include <fmt/format.h>

#include <chrono>

namespace f1dash::ui::widgets {

ftxui::Element HeaderWidget::render(const core::AppSnapshot& snapshot) const {
    using namespace ftxui;

    std::string updated;
    if (snapshot.last_updated.time_since_epoch().count() == 0) {
        updated = "waiting for data";
    } else {
        std::time_t t = std::chrono::system_clock::to_time_t(snapshot.last_updated);
        std::tm tm = *std::localtime(&t);
        updated = fmt::format("{:%H:%M:%S}", tm);
    }

    const auto title = fmt::format("F1 DASHBOARD  |  {}  |  {}",
                                   snapshot.session.session_name,
                                   snapshot.session.circuit_short_name.empty() ? snapshot.session.country_name
                                                                               : snapshot.session.circuit_short_name);

    const char* status = "LIVE";
    auto status_color = Color::Green;
    if (snapshot.loading) {
        status = "SYNCING";
        status_color = Color::Yellow;
    } else if (snapshot.is_historical) {
        status = "HISTORICAL";
        status_color = Color::CyanLight;
    }

    return hbox({
               text("  " + title) | bold | color(Color::White),
               filler(),
               text(fmt::format("{}  |  updated {}", status, updated)) | bold | color(status_color),
           }) |
           borderRounded | bgcolor(Color::RGB(20, 24, 34));
}

}  // namespace f1dash::ui::widgets

