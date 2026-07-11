#include "ui/components/main_component.h"

#include "core/derived.h"
#include "ui/help_overlay.h"

#include <fmt/chrono.h>
#include <fmt/format.h>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <chrono>
#include <ctime>
#include <string>
#include <utility>

namespace f1dash::ui {
namespace {

// Connection-loss banner: shown once two-plus consecutive fetches have failed,
// stating when the on-screen data was last good. Dismisses itself when a
// successful fetch resets the failure count.
ftxui::Element connection_banner(const core::AppSnapshot& snapshot) {
    using namespace ftxui;
    std::string detail = "no data received yet";
    if (snapshot.last_updated.time_since_epoch().count() != 0) {
        const std::time_t t = std::chrono::system_clock::to_time_t(snapshot.last_updated);
        std::tm tm = *std::localtime(&t);
        detail = fmt::format("showing data from {:%H:%M:%S}", tm);
    }
    return text(fmt::format(" ⚠  Connection lost — {}, retrying… ", detail)) |
           bold | color(Color::Black) | bgcolor(Color::Yellow) | size(HEIGHT, EQUAL, 1);
}

}  // namespace

MainComponent::MainComponent(core::AppState& state, Callbacks callbacks)
    : state_{state}, callbacks_{std::move(callbacks)} {
    tab_bar_ = std::make_shared<TabBarComponent>(
        [this] { return current_tab_; },
        [this](int tab) { current_tab_ = tab; });

    leaderboard_ = std::make_shared<LeaderboardComponent>(
        [this]() -> const core::AppSnapshot& { return snapshot_; },
        [this] { return selected_driver_; },
        [this](int index) {
            selected_driver_ = core::clamp_driver_index(snapshot_, index);
            focused_panel_ = 0;
        },
        [this] { return focused_panel_ == 0; },
        [this] { return callbacks_.get_config ? callbacks_.get_config() : core::Config{}; });

    analytics_ = std::make_shared<AnalyticsComponent>(
        [this]() -> const core::AppSnapshot& { return snapshot_; },
        [this] { return core::derive_driver_laps(snapshot_, selected_driver_); },
        [this] {
            if (snapshot_.leaderboard.empty()) {
                return -1;
            }
            const auto idx = core::clamp_driver_index(snapshot_, selected_driver_);
            return snapshot_.leaderboard[static_cast<std::size_t>(idx)].driver_number;
        });

    selector_ = std::make_shared<SessionSelectorComponent>(
        [this]() -> const core::AppSnapshot& { return snapshot_; },
        [this](const models::Session& session) {
            selector_open_ = false;
            callbacks_.select_session(std::to_string(session.session_key));
        },
        [this] { selector_open_ = false; });

    standings_ = std::make_shared<StandingsComponent>(
        [this]() -> const core::AppSnapshot& { return snapshot_; });

    options_ = std::make_shared<OptionsComponent>(
        [this] { return callbacks_.get_config ? callbacks_.get_config() : core::Config{}; },
        [this](core::Config config) { if (callbacks_.update_config) callbacks_.update_config(std::move(config)); },
        [this] { options_open_ = false; });

    footer_ = std::make_shared<FooterComponent>(
        [this]() -> const core::AppSnapshot& { return snapshot_; },
        FooterComponent::Callbacks{
            .quit = [this] { callbacks_.quit(); },
            .refresh = [this] { callbacks_.refresh_now(); },
            .sessions = [this] { if (!snapshot_.historical_sessions.empty()) selector_open_ = true; },
            .options = [this] { options_open_ = true; },
            .help = [this] { help_open_ = true; },
        });
}

ftxui::Element MainComponent::Render() {
    using namespace ftxui;

    snapshot_ = state_.snapshot();
    selected_driver_ = core::clamp_driver_index(snapshot_, selected_driver_);

    Element content = text("No data");

    if (current_tab_ == 0) {
        const core::Config cfg = callbacks_.get_config ? callbacks_.get_config() : core::Config{};

        Elements left_items;
        left_items.push_back(leaderboard_->Render() | flex_grow);
        if (cfg.show_weather) {
            left_items.push_back(weather_.render(snapshot_.weather, focused_panel_ == 2) |
                                 size(HEIGHT, GREATER_THAN, 10));
        }
        auto left_column = vbox(std::move(left_items));

        Elements right_items;
        if (cfg.show_comparison) {
            const auto comparison = core::derive_comparison(snapshot_, selected_driver_);
            right_items.push_back(comparison_.render(comparison, focused_panel_ == 1) | flex_grow);
        }
        if (cfg.show_session_info) {
            right_items.push_back(
                window(text(" SESSION INFO") | bold | color(Color::Cyan),
                       vbox({
                           hbox(text("Type: ") | color(Color::GrayLight), text(snapshot_.session.session_type)),
                           hbox(text("Country: ") | color(Color::GrayLight),
                                text(snapshot_.session.country_name.empty() ? "--" : snapshot_.session.country_name)),
                           hbox(text("Circuit: ") | color(Color::GrayLight),
                                text(snapshot_.session.circuit_short_name.empty() ? "--" : snapshot_.session.circuit_short_name)),
                           hbox(text("Session key: ") | color(Color::GrayLight),
                                text(std::to_string(snapshot_.session.session_key))),
                       })) |
                color(focused_panel_ == 3 ? Color::Yellow : Color::BlueLight) | size(HEIGHT, GREATER_THAN, 10));
        }

        if (right_items.empty()) {
            content = left_column | flex;  // no right-column panels: leaderboard fills the width
        } else {
            content = hbox({
                          left_column | flex_grow,
                          vbox(std::move(right_items)) | flex_grow,
                      }) | flex;
        }
    } else if (current_tab_ == 1) {
        content = analytics_->Render();
    } else if (current_tab_ == 2) {
        content = standings_->Render();
    }

    Elements stack;
    stack.push_back(hbox({
                        header_.render(snapshot_) | flex_grow,
                        window(text(" TABS "), tab_bar_->Render()) | size(HEIGHT, EQUAL, 3),
                    }) | size(HEIGHT, EQUAL, 3));
    if (snapshot_.consecutive_failures >= 2) {
        stack.push_back(connection_banner(snapshot_));
    }
    stack.push_back(content);
    stack.push_back(footer_->Render() | size(HEIGHT, EQUAL, 3));
    auto main_layout = vbox(std::move(stack)) | bgcolor(Color::RGB(12, 15, 21));

    if (help_open_) {
        return dbox({main_layout, help_overlay()});
    }
    if (options_open_) {
        return dbox({main_layout, options_->Render()});
    }
    if (selector_open_ && !snapshot_.historical_sessions.empty()) {
        return dbox({
            main_layout,
            selector_->Render(),
        });
    }

    return main_layout;
}

bool MainComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    if (event == Event::Character('q') || event == Event::Character('Q')) {
        callbacks_.quit();
        return true;
    }

    // Help modal: swallows everything; Esc / h / ? close it.
    if (help_open_) {
        if (event == Event::Escape || event == Event::Character('h') || event == Event::Character('?')) {
            help_open_ = false;
        }
        return true;
    }

    // Options modal owns its input (Esc closes).
    if (options_open_) {
        return options_->OnEvent(event);
    }

    // Modal: while the selector is open it owns all input except quit, so it
    // can handle Esc itself (step back a level, then close).
    if (selector_open_) {
        return selector_->OnEvent(event);
    }

    if (event == Event::Character('h') || event == Event::Character('?')) {
        help_open_ = true;
        return true;
    }
    if (event == Event::Character('o') || event == Event::Character('O')) {
        options_open_ = true;
        return true;
    }
    if (event == Event::Character('r') || event == Event::Character('R')) {
        callbacks_.refresh_now();
        return true;
    }
    if (event == Event::Character('s') || event == Event::Character('S')) {
        if (!snapshot_.historical_sessions.empty()) {
            selector_open_ = true;
        }
        return true;
    }
    if (event == Event::Character('1')) {
        current_tab_ = 0;
        return true;
    }
    if (event == Event::Character('2')) {
        current_tab_ = 1;
        return true;
    }
    if (event == Event::Character('3')) {
        current_tab_ = 2;
        return true;
    }

    if (event == Event::Tab) {
        focused_panel_ = (focused_panel_ + 1) % k_focusable_panels;
        return true;
    }

    if (event.is_mouse()) {
        if (footer_->OnEvent(event)) {
            return true;
        }
        if (tab_bar_->OnEvent(event)) {
            return true;
        }
        if (current_tab_ == 0 && leaderboard_->OnEvent(event)) {
            return true;
        }
        if (current_tab_ == 1 && analytics_->OnEvent(event)) {
            return true;
        }
        if (current_tab_ == 2 && standings_->OnEvent(event)) {
            return true;
        }
        return false;
    }

    // Remaining keyboard input goes to the active tab's panel.
    if (current_tab_ == 0 && focused_panel_ == 0) {
        return leaderboard_->OnEvent(event);
    }
    if (current_tab_ == 1) {
        return analytics_->OnEvent(event);
    }
    if (current_tab_ == 2) {
        return standings_->OnEvent(event);
    }
    return false;
}

}  // namespace f1dash::ui
