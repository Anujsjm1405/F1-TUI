#include "ui/components/session_selector_component.h"

#include "core/derived.h"

#include <ctime>
#include <fmt/format.h>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <string>
#include <utility>

namespace f1dash::ui {
namespace {

std::string now_utc_iso() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    gmtime_r(&t, &tm);
    char buffer[20];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &tm);
    return buffer;
}

std::string date_only(const std::string& iso) {
    return iso.size() >= 10 ? iso.substr(0, 10) : iso;
}

}  // namespace

SessionSelectorComponent::SessionSelectorComponent(std::function<const core::AppSnapshot&()> snapshot,
                                                   std::function<void(const models::Session&)> on_pick,
                                                   std::function<void()> on_close)
    : snapshot_{std::move(snapshot)}, on_pick_{std::move(on_pick)}, on_close_{std::move(on_close)} {}

std::vector<models::Meeting> SessionSelectorComponent::meetings() const {
    return core::group_sessions_by_meeting(snapshot_().historical_sessions, now_utc_iso());
}

ftxui::Element SessionSelectorComponent::Render() {
    using namespace ftxui;

    const auto all = meetings();

    Elements rows;
    std::string title;
    std::string hint;
    int count = 0;

    if (level_ == Level::Weekend) {
        title = "  SELECT GRAND PRIX WEEKEND  ";
        hint = " ↑↓ move · Enter open · Esc close ";
        count = static_cast<int>(all.size());
        weekend_idx_ = std::clamp(weekend_idx_, 0, std::max(0, count - 1));
        scroll_offset_ = std::clamp(scroll_offset_, 0, std::max(0, count - k_visible_rows));
        if (weekend_idx_ < scroll_offset_) scroll_offset_ = weekend_idx_;
        if (weekend_idx_ >= scroll_offset_ + k_visible_rows) scroll_offset_ = weekend_idx_ - k_visible_rows + 1;

        const int shown = std::max(0, std::min(count - scroll_offset_, k_visible_rows));
        row_boxes_.assign(static_cast<std::size_t>(shown), Box{});
        for (int slot = 0; slot < shown; ++slot) {
            const int i = scroll_offset_ + slot;
            const auto& m = all[static_cast<std::size_t>(i)];
            auto label = fmt::format(" [{}] {} — {} ({} sessions) ", date_only(m.date_start),
                                     m.circuit_short_name.empty() ? m.country_name : m.circuit_short_name,
                                     m.country_name, m.sessions.size());
            auto element = text(label);
            if (i == weekend_idx_) {
                element = element | inverted | color(Color::Yellow);
            } else if (i == hovered_) {
                element = element | bgcolor(Color::RGB(60, 60, 20));
            }
            rows.push_back(element | reflect(row_boxes_[static_cast<std::size_t>(slot)]));
        }
    } else {
        if (weekend_idx_ < 0 || weekend_idx_ >= static_cast<int>(all.size())) {
            level_ = Level::Weekend;  // list changed underneath; back out safely
            return Render();
        }
        const auto& weekend = all[static_cast<std::size_t>(weekend_idx_)];
        const auto& sessions = weekend.sessions;
        title = fmt::format("  {} — SELECT SESSION  ",
                            weekend.circuit_short_name.empty() ? weekend.country_name : weekend.circuit_short_name);
        hint = " ↑↓ move · Enter load · Esc back ";
        count = static_cast<int>(sessions.size());
        session_idx_ = std::clamp(session_idx_, 0, std::max(0, count - 1));
        scroll_offset_ = std::clamp(scroll_offset_, 0, std::max(0, count - k_visible_rows));
        if (session_idx_ < scroll_offset_) scroll_offset_ = session_idx_;
        if (session_idx_ >= scroll_offset_ + k_visible_rows) scroll_offset_ = session_idx_ - k_visible_rows + 1;

        const int shown = std::max(0, std::min(count - scroll_offset_, k_visible_rows));
        row_boxes_.assign(static_cast<std::size_t>(shown), Box{});
        for (int slot = 0; slot < shown; ++slot) {
            const int i = scroll_offset_ + slot;
            const auto& s = sessions[static_cast<std::size_t>(i)];
            auto label = fmt::format(" [{}] {}  ({}) ", date_only(s.date_start), s.session_name, s.session_type);
            auto element = text(label);
            if (i == session_idx_) {
                element = element | inverted | color(Color::Yellow);
            } else if (i == hovered_) {
                element = element | bgcolor(Color::RGB(60, 60, 20));
            }
            rows.push_back(element | reflect(row_boxes_[static_cast<std::size_t>(slot)]));
        }
    }

    if (rows.empty()) {
        rows.push_back(text(" No sessions available ") | color(Color::GrayLight));
    }

    const bool more_above = scroll_offset_ > 0;
    const bool more_below = scroll_offset_ + k_visible_rows < count;

    Elements dialog;
    dialog.push_back(text(title) | bold | color(Color::Yellow) | center);
    dialog.push_back(separator());
    dialog.push_back(text(more_above ? "   ▲ more" : "") | color(Color::GrayDark));
    for (auto& row : rows) dialog.push_back(std::move(row));
    dialog.push_back(text(more_below ? "   ▼ more" : "") | color(Color::GrayDark));
    dialog.push_back(separator());
    dialog.push_back(text(hint) | color(Color::GrayLight) | center);

    return vbox(std::move(dialog)) | borderDouble | color(Color::Yellow) |
           bgcolor(Color::RGB(12, 15, 21)) | clear_under | center | size(WIDTH, LESS_THAN, 64);
}

void SessionSelectorComponent::move_selection(int delta, int count) {
    int& idx = (level_ == Level::Weekend) ? weekend_idx_ : session_idx_;
    idx = std::clamp(idx + delta, 0, std::max(0, count - 1));
}

void SessionSelectorComponent::scroll(int delta, int count) {
    scroll_offset_ = std::clamp(scroll_offset_ + delta, 0, std::max(0, count - k_visible_rows));
}

bool SessionSelectorComponent::OnEvent(ftxui::Event event) {
    using namespace ftxui;

    const auto all = meetings();
    const int count = (level_ == Level::Weekend)
                          ? static_cast<int>(all.size())
                          : (weekend_idx_ >= 0 && weekend_idx_ < static_cast<int>(all.size())
                                 ? static_cast<int>(all[static_cast<std::size_t>(weekend_idx_)].sessions.size())
                                 : 0);

    const auto enter = [&]() {
        if (level_ == Level::Weekend) {
            if (count == 0) return;
            level_ = Level::Session;
            session_idx_ = 0;
            scroll_offset_ = 0;
        } else {
            const auto& sessions = all[static_cast<std::size_t>(weekend_idx_)].sessions;
            if (session_idx_ >= 0 && session_idx_ < static_cast<int>(sessions.size())) {
                on_pick_(sessions[static_cast<std::size_t>(session_idx_)]);
            }
        }
    };

    if (event.is_mouse()) {
        const auto& mouse = event.mouse();
        hovered_ = -1;
        for (std::size_t i = 0; i < row_boxes_.size(); ++i) {
            if (row_boxes_[i].Contain(mouse.x, mouse.y)) {
                hovered_ = scroll_offset_ + static_cast<int>(i);
                break;
            }
        }
        if (mouse.button == Mouse::WheelUp) { scroll(-1, count); return true; }
        if (mouse.button == Mouse::WheelDown) { scroll(1, count); return true; }
        if (hovered_ >= 0 && mouse.button == Mouse::Left && mouse.motion == Mouse::Pressed) {
            (level_ == Level::Weekend ? weekend_idx_ : session_idx_) = hovered_;
            enter();
            return true;
        }
        return hovered_ >= 0;
    }

    if (event == Event::ArrowDown) { move_selection(1, count); return true; }
    if (event == Event::ArrowUp) { move_selection(-1, count); return true; }
    if (event == Event::PageDown) { scroll(k_visible_rows, count); move_selection(k_visible_rows, count); return true; }
    if (event == Event::PageUp) { scroll(-k_visible_rows, count); move_selection(-k_visible_rows, count); return true; }
    if (event == Event::Return) { enter(); return true; }
    if (event == Event::Escape) {
        if (level_ == Level::Session) {
            level_ = Level::Weekend;
            scroll_offset_ = 0;
        } else {
            on_close_();
        }
        return true;
    }
    return false;
}

}  // namespace f1dash::ui
