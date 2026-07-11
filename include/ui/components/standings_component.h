#pragma once

#include "core/app_state.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>

namespace f1dash::ui {

// Standings tab: driver and constructor tables, team-colored and scrollable
// (wheel over a table, or PgUp/PgDn for the driver table). Shows a loading
// notice until the season aggregation completes.
class StandingsComponent : public ftxui::ComponentBase {
public:
    explicit StandingsComponent(std::function<const core::AppSnapshot&()> snapshot);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    std::function<const core::AppSnapshot&()> snapshot_;
    int driver_scroll_{0};
    int constructor_scroll_{0};
    int driver_visible_{18};
    int constructor_visible_{12};
    ftxui::Box driver_box_;
    ftxui::Box constructor_box_;
};

}  // namespace f1dash::ui
