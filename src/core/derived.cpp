#include "core/derived.h"

#include <algorithm>
#include <map>
#include <optional>
#include <vector>

namespace f1dash::core {
namespace {

// snapshot.laps holds every lap; return the driver's latest (highest lap
// number, falling back to last in order) for the comparison panel.
std::optional<models::Lap> find_lap(const std::vector<models::Lap>& laps, int driver_number) {
    std::optional<models::Lap> latest;
    for (const auto& lap : laps) {
        if (lap.driver_number != driver_number) {
            continue;
        }
        if (!latest.has_value() || lap.lap_number.value_or(0) >= latest->lap_number.value_or(0)) {
            latest = lap;
        }
    }
    return latest;
}

}  // namespace

int clamp_driver_index(const AppSnapshot& snapshot, int index) {
    return std::clamp(index, 0, std::max(0, static_cast<int>(snapshot.leaderboard.size()) - 1));
}

models::Comparison derive_comparison(const AppSnapshot& snapshot, int selected_driver_index) {
    models::Comparison comparison;
    if (snapshot.leaderboard.empty()) {
        return comparison;
    }

    const auto primary_index = clamp_driver_index(snapshot, selected_driver_index);
    const auto secondary_index = snapshot.leaderboard.size() > 1U
                                     ? (primary_index == 0 ? 1 : primary_index - 1)
                                     : primary_index;

    comparison.primary_driver = snapshot.leaderboard.at(static_cast<std::size_t>(primary_index));
    comparison.secondary_driver = snapshot.leaderboard.at(static_cast<std::size_t>(secondary_index));
    comparison.primary_lap = find_lap(snapshot.laps, comparison.primary_driver->driver_number);
    comparison.secondary_lap = find_lap(snapshot.laps, comparison.secondary_driver->driver_number);

    if (comparison.primary_driver->last_lap_seconds.has_value() &&
        comparison.secondary_driver->last_lap_seconds.has_value()) {
        comparison.lap_delta_seconds = *comparison.secondary_driver->last_lap_seconds -
                                       *comparison.primary_driver->last_lap_seconds;
    }
    return comparison;
}

std::vector<models::Meeting> group_sessions_by_meeting(const std::vector<models::Session>& sessions,
                                                       const std::string& now_iso) {
    std::map<int, models::Meeting> by_key;
    for (const auto& session : sessions) {
        // Drop not-yet-run sessions (ISO strings sort chronologically; compare
        // the leading "YYYY-MM-DDTHH:MM:SS", ignoring any timezone suffix).
        if (!session.date_start.empty() && session.date_start.substr(0, 19) > now_iso) {
            continue;
        }
        auto& meeting = by_key[session.meeting_key];
        meeting.meeting_key = session.meeting_key;
        if (meeting.circuit_short_name.empty()) {
            meeting.circuit_short_name = session.circuit_short_name;
        }
        if (meeting.country_name.empty()) {
            meeting.country_name = session.country_name;
        }
        meeting.sessions.push_back(session);
    }

    std::vector<models::Meeting> meetings;
    meetings.reserve(by_key.size());
    for (auto& [_, meeting] : by_key) {
        std::sort(meeting.sessions.begin(), meeting.sessions.end(),
                  [](const auto& a, const auto& b) { return a.date_start < b.date_start; });
        meeting.date_start = meeting.sessions.empty() ? "" : meeting.sessions.front().date_start;
        meetings.push_back(std::move(meeting));
    }
    std::sort(meetings.begin(), meetings.end(),
              [](const auto& a, const auto& b) { return a.date_start > b.date_start; });
    return meetings;
}

std::vector<models::Lap> derive_driver_laps(const AppSnapshot& snapshot, int selected_driver_index) {
    std::vector<models::Lap> driver_laps;
    if (snapshot.leaderboard.empty()) {
        return driver_laps;
    }
    const auto primary_index = clamp_driver_index(snapshot, selected_driver_index);
    const auto driver_number = snapshot.leaderboard.at(static_cast<std::size_t>(primary_index)).driver_number;
    for (const auto& lap : snapshot.laps) {
        if (lap.driver_number == driver_number) {
            driver_laps.push_back(lap);
        }
    }
    std::sort(driver_laps.begin(), driver_laps.end(), [](const auto& a, const auto& b) {
        return a.lap_number.value_or(0) > b.lap_number.value_or(0);
    });
    return driver_laps;
}

}  // namespace f1dash::core
