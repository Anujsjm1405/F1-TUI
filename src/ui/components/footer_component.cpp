#include "ui/components/footer_component.h"

#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>

#include <utility>

namespace f1dash::ui {

FooterComponent::FooterComponent(std::function<const core::AppSnapshot&()> snapshot, Callbacks callbacks)
    : snapshot_{std::move(snapshot)}, callbacks_{std::move(callbacks)}, buttons_{keymap::footer_buttons()} {}

ftxui::Element FooterComponent::Render() {
    using namespace ftxui;

    button_boxes_.assign(buttons_.size(), Box{});
    Elements cells;
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        auto label = text(" " + buttons_[i].label + " ");
        if (static_cast<int>(i) == hovered_) {
            label = label | bold | color(Color::Black) | bgcolor(Color::Cyan);
        } else {
            label = label | color(Color::CyanLight) | bgcolor(Color::RGB(30, 36, 48));
        }
        cells.push_back(label | reflect(button_boxes_[i]));
        cells.push_back(text(" "));
    }

    const auto& snapshot = snapshot_();
    auto status = snapshot.error_message.value_or("OpenF1 live data");
    auto status_color = snapshot.error_message.has_value() ? Color::RedLight : Color::GreenLight;

    return hbox({
               text("  "),
               hbox(std::move(cells)),
               filler(),
               text(status + "  ") | color(status_color),
           }) |
           borderRounded | bgcolor(Color::RGB(20, 24, 34));
}

void FooterComponent::invoke(keymap::Action action) {
    switch (action) {
        case keymap::Action::Quit: if (callbacks_.quit) callbacks_.quit(); break;
        case keymap::Action::Refresh: if (callbacks_.refresh) callbacks_.refresh(); break;
        case keymap::Action::Sessions: if (callbacks_.sessions) callbacks_.sessions(); break;
        case keymap::Action::Options: if (callbacks_.options) callbacks_.options(); break;
        case keymap::Action::Help: if (callbacks_.help) callbacks_.help(); break;
    }
}

bool FooterComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    if (!event.is_mouse()) {
        return false;
    }
    const auto& mouse = event.mouse();
    hovered_ = -1;
    for (std::size_t i = 0; i < button_boxes_.size(); ++i) {
        if (button_boxes_[i].Contain(mouse.x, mouse.y)) {
            hovered_ = static_cast<int>(i);
            break;
        }
    }
    if (hovered_ >= 0 && mouse.button == Mouse::Left && mouse.motion == Mouse::Pressed) {
        invoke(buttons_[static_cast<std::size_t>(hovered_)].action);
        return true;
    }
    return hovered_ >= 0;
}

}  // namespace f1dash::ui
