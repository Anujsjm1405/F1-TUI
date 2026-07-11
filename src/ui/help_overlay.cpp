#include "ui/help_overlay.h"

#include "ui/keymap.h"

#include <utility>

namespace f1dash::ui {

ftxui::Element help_overlay() {
    using namespace ftxui;

    Elements rows;
    rows.push_back(text("  KEYBOARD & MOUSE  ") | bold | color(Color::Cyan) | center);
    rows.push_back(separator());

    for (const auto& group : keymap::help_groups()) {
        rows.push_back(text(" " + group.title) | bold | color(Color::Yellow));
        for (const auto& binding : group.bindings) {
            rows.push_back(hbox({
                text("  " + binding.keys) | color(Color::White) | size(WIDTH, EQUAL, 16),
                text(binding.action) | color(Color::GrayLight),
            }));
        }
        rows.push_back(text(""));
    }
    rows.push_back(separator());
    rows.push_back(text(" Esc / h / ? to close ") | color(Color::GrayLight) | center);

    return vbox(std::move(rows)) | borderDouble | color(Color::Cyan) |
           bgcolor(Color::RGB(12, 15, 21)) | clear_under | center | size(WIDTH, LESS_THAN, 64);
}

}  // namespace f1dash::ui
