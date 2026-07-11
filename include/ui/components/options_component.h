#pragma once

#include "core/config.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <vector>

namespace f1dash::ui {

// Modal options menu over the persisted Config: refresh interval, live-panel
// visibility, and leaderboard column toggles. Reads/writes the whole Config
// through callbacks so persistence stays in App. Keyboard: up/down move,
// left/right or space toggle/adjust, Esc closes. Mouse: click a row.
class OptionsComponent : public ftxui::ComponentBase {
public:
    OptionsComponent(std::function<core::Config()> get_config,
                     std::function<void(core::Config)> set_config,
                     std::function<void()> on_close);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    void activate(int row, int direction);  // direction: -1, +1, or 0 (toggle)

    std::function<core::Config()> get_config_;
    std::function<void(core::Config)> set_config_;
    std::function<void()> on_close_;

    int cursor_{0};
    std::vector<ftxui::Box> row_boxes_;
};

}  // namespace f1dash::ui
