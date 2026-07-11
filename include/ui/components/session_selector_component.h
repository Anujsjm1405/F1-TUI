#pragma once

#include "core/app_state.h"
#include "models/meeting.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <vector>

namespace f1dash::ui {

// Modal two-level session picker: first a Grand Prix weekend, then one of its
// sessions. Both levels scroll (wheel / PgUp / PgDn / arrows). Esc steps back
// from the session level to the weekend level, then closes. Open/closed state
// lives in MainComponent, which routes events here only while the dialog is
// open. Render() returns just the dialog element.
class SessionSelectorComponent : public ftxui::ComponentBase {
public:
    SessionSelectorComponent(std::function<const core::AppSnapshot&()> snapshot,
                             std::function<void(const models::Session&)> on_pick,
                             std::function<void()> on_close);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    enum class Level { Weekend, Session };

    [[nodiscard]] std::vector<models::Meeting> meetings() const;
    void move_selection(int delta, int count);
    void scroll(int delta, int count);

    std::function<const core::AppSnapshot&()> snapshot_;
    std::function<void(const models::Session&)> on_pick_;
    std::function<void()> on_close_;

    Level level_{Level::Weekend};
    int weekend_idx_{0};
    int session_idx_{0};
    int scroll_offset_{0};
    int hovered_{-1};
    std::vector<ftxui::Box> row_boxes_;

    static constexpr int k_visible_rows = 14;
};

}  // namespace f1dash::ui
