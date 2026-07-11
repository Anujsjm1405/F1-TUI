#pragma once

#include "core/app_state.h"
#include "models/lap.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <vector>

namespace f1dash::ui {

// Interactive Analytics tab: lap history and pit-stop log scroll (wheel over the
// panel, or PgUp/PgDn), and the circuit map sizes itself to its panel each
// frame while preserving the track's aspect ratio. The lap-history view resets
// when the selected driver changes. Selection lives in MainComponent and is
// supplied through the callbacks.
class AnalyticsComponent : public ftxui::ComponentBase {
public:
    AnalyticsComponent(std::function<const core::AppSnapshot&()> snapshot,
                       std::function<std::vector<models::Lap>()> driver_laps,
                       std::function<int()> selected_driver_number);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    std::function<const core::AppSnapshot&()> snapshot_;
    std::function<std::vector<models::Lap>()> driver_laps_;
    std::function<int()> selected_driver_number_;

    int lap_scroll_{0};
    int pit_scroll_{0};
    int lap_visible_{10};
    int pit_visible_{8};
    int last_driver_{-1};

    ftxui::Box lap_box_;
    ftxui::Box pit_box_;
    ftxui::Box map_box_;
};

}  // namespace f1dash::ui
