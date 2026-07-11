#pragma once

#include <string>
#include <vector>

namespace f1dash::ui::keymap {

// Single source of truth for key bindings. The help overlay renders help_groups()
// and the footer renders footer_buttons(); the two can never drift because both
// come from here. Keep this in sync with MainComponent::OnEvent — this file
// documents the bindings, OnEvent implements them.

struct Binding {
    std::string keys;
    std::string action;
};

struct Group {
    std::string title;
    std::vector<Binding> bindings;
};

// A footer button: a visible label, the character that triggers the same action
// from the keyboard, and an action id the footer maps to a callback.
enum class Action { Quit, Refresh, Sessions, Options, Help };

struct FooterButton {
    std::string label;
    Action action;
};

[[nodiscard]] std::vector<Group> help_groups();
[[nodiscard]] std::vector<FooterButton> footer_buttons();

}  // namespace f1dash::ui::keymap
