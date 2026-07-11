#pragma once

#include "core/app_state.h"
#include "ui/keymap.h"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <vector>

namespace f1dash::ui {

// Slim footer: a row of clickable buttons (from keymap::footer_buttons()) plus a
// status message. Clicking a button invokes the matching action; hovering
// highlights it. Replaces the old wall-of-hints footer.
class FooterComponent : public ftxui::ComponentBase {
public:
    struct Callbacks {
        std::function<void()> quit;
        std::function<void()> refresh;
        std::function<void()> sessions;
        std::function<void()> options;
        std::function<void()> help;
    };

    FooterComponent(std::function<const core::AppSnapshot&()> snapshot, Callbacks callbacks);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    void invoke(keymap::Action action);

    std::function<const core::AppSnapshot&()> snapshot_;
    Callbacks callbacks_;
    std::vector<keymap::FooterButton> buttons_;
    std::vector<ftxui::Box> button_boxes_;
    int hovered_{-1};
};

}  // namespace f1dash::ui
