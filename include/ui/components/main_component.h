#pragma once

#include "core/app_state.h"
#include "core/config.h"
#include "ui/components/analytics_component.h"
#include "ui/components/footer_component.h"
#include "ui/components/leaderboard_component.h"
#include "ui/components/options_component.h"
#include "ui/components/session_selector_component.h"
#include "ui/components/standings_component.h"
#include "ui/components/tab_bar_component.h"
#include "ui/widgets/comparison/comparison_widget.h"
#include "ui/widgets/header/header_widget.h"
#include "ui/widgets/weather/weather_widget.h"

#include <ftxui/component/component_base.hpp>

#include <functional>
#include <memory>
#include <string>

namespace f1dash::ui {

// Composition root for the whole UI. Owns the transient UI state (current
// tab, panel focus, driver selection, open dialogs), refreshes its snapshot
// copy from AppState once per frame, handles global keys, and routes the
// remaining events to the interactive child components.
class MainComponent : public ftxui::ComponentBase {
public:
    struct Callbacks {
        std::function<void()> quit;
        std::function<void()> refresh_now;
        std::function<void(std::string)> select_session;  // session key
        std::function<core::Config()> get_config;
        std::function<void(core::Config)> update_config;
    };

    MainComponent(core::AppState& state, Callbacks callbacks);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    static constexpr int k_focusable_panels = 4;  // leaderboard, comparison, weather, session info

    core::AppState& state_;
    Callbacks callbacks_;

    core::AppSnapshot snapshot_;  // refreshed at the start of every frame
    int current_tab_{0};
    int focused_panel_{0};
    int selected_driver_{0};
    bool selector_open_{false};
    bool help_open_{false};
    bool options_open_{false};

    std::shared_ptr<TabBarComponent> tab_bar_;
    std::shared_ptr<LeaderboardComponent> leaderboard_;
    std::shared_ptr<SessionSelectorComponent> selector_;
    std::shared_ptr<AnalyticsComponent> analytics_;
    std::shared_ptr<StandingsComponent> standings_;
    std::shared_ptr<OptionsComponent> options_;
    std::shared_ptr<FooterComponent> footer_;

    widgets::HeaderWidget header_;
    widgets::ComparisonWidget comparison_;
    widgets::WeatherWidget weather_;
};

}  // namespace f1dash::ui
