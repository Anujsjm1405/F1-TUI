#include "ui/components/tab_bar_component.h"

#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>

#include <string>
#include <utility>

namespace f1dash::ui {
namespace {

constexpr const char* k_active_labels[] = {" [1: LIVE TIMING] ", " [2: ANALYTICS] ", " [3: STANDINGS] "};
constexpr const char* k_inactive_labels[] = {"  1: Live Timing  ", "  2: Analytics  ", "  3: Standings  "};

}  // namespace

TabBarComponent::TabBarComponent(std::function<int()> current_tab, std::function<void(int)> on_select)
    : current_tab_{std::move(current_tab)}, on_select_{std::move(on_select)} {}

ftxui::Element TabBarComponent::Render() {
    using namespace ftxui;

    const auto active = current_tab_();
    Elements tabs;
    for (int i = 0; i < k_tab_count; ++i) {
        auto label = text(i == active ? k_active_labels[i] : k_inactive_labels[i]);
        if (i == active) {
            label = label | bold | color(Color::Cyan);
        } else if (i == hovered_tab_) {
            label = label | bold | color(Color::White);
        } else {
            label = label | color(Color::GrayLight);
        }
        tabs.push_back(label | reflect(tab_boxes_[static_cast<std::size_t>(i)]));
    }
    return hbox(std::move(tabs));
}

bool TabBarComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    if (!event.is_mouse()) {
        return false;
    }

    const auto& mouse = event.mouse();
    hovered_tab_ = -1;
    for (int i = 0; i < k_tab_count; ++i) {
        if (tab_boxes_[static_cast<std::size_t>(i)].Contain(mouse.x, mouse.y)) {
            hovered_tab_ = i;
            break;
        }
    }

    if (hovered_tab_ >= 0 && mouse.button == Mouse::Left && mouse.motion == Mouse::Pressed) {
        on_select_(hovered_tab_);
        return true;
    }
    return false;
}

}  // namespace f1dash::ui
