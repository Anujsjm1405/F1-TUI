#pragma once

#include "core/app_state.h"
#include "core/config.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <vector>

namespace f1dash::ui {

// Interactive leaderboard: scrolls with the mouse wheel / PgUp / PgDn, selects
// a driver on click, highlights the hovered row, and moves the selection with
// the arrow keys while focused. Owns its scroll and hover state; the selected
// driver lives in MainComponent and is read/written through the callbacks.
class LeaderboardComponent : public ftxui::ComponentBase {
public:
    LeaderboardComponent(std::function<const core::AppSnapshot&()> snapshot,
                         std::function<int()> selected_index,
                         std::function<void(int)> on_select,
                         std::function<bool()> focused,
                         std::function<core::Config()> config);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    void ensure_visible(int index);

    std::function<const core::AppSnapshot&()> snapshot_;
    std::function<int()> selected_index_;
    std::function<void(int)> on_select_;
    std::function<bool()> focused_;
    std::function<core::Config()> config_;

    int scroll_offset_{0};
    int visible_rows_{20};
    int first_visible_{0};
    int hovered_row_{-1};
    ftxui::Box box_;
    std::vector<ftxui::Box> row_boxes_;
};

}  // namespace f1dash::ui
