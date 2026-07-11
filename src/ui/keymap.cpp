#include "ui/keymap.h"

namespace f1dash::ui::keymap {

std::vector<Group> help_groups() {
    return {
        {"Global", {
            {"q", "Quit"},
            {"r", "Refresh now"},
            {"s", "Session selector"},
            {"o", "Options"},
            {"h  ?", "Toggle this help"},
            {"1  2  3", "Switch tab (Live / Analytics / Standings)"},
            {"Tab", "Cycle panel focus"},
            {"Esc", "Close dialog / step back"},
        }},
        {"Lists & tables", {
            {"↑  ↓", "Move selection"},
            {"PgUp  PgDn", "Page up / down"},
            {"Wheel", "Scroll"},
            {"Enter", "Confirm / open"},
        }},
        {"Mouse", {
            {"Click", "Switch tab, select driver, drill into session, footer buttons"},
            {"Hover", "Highlight the row or control under the cursor"},
        }},
    };
}

std::vector<FooterButton> footer_buttons() {
    return {
        {"Quit", Action::Quit},
        {"Refresh", Action::Refresh},
        {"Sessions", Action::Sessions},
        {"Options", Action::Options},
        {"Help", Action::Help},
    };
}

}  // namespace f1dash::ui::keymap
