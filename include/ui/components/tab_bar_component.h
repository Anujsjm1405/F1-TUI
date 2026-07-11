#pragma once

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <array>
#include <functional>

namespace f1dash::ui {

// Clickable tab bar. Owns hover state; the current tab lives in MainComponent
// and is read/written through the callbacks.
class TabBarComponent : public ftxui::ComponentBase {
public:
    TabBarComponent(std::function<int()> current_tab, std::function<void(int)> on_select);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    static constexpr int k_tab_count = 3;

    std::function<int()> current_tab_;
    std::function<void(int)> on_select_;
    std::array<ftxui::Box, k_tab_count> tab_boxes_{};
    int hovered_tab_{-1};
};

}  // namespace f1dash::ui
