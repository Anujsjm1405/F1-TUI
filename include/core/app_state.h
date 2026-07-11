#pragma once

#include "models/driver.h"
#include "models/lap.h"
#include "models/session.h"
#include "models/weather.h"
#include "models/pit_stop.h"
#include "models/standings.h"

#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace f1dash::core {

// Pure data published by the network thread. Transient UI state (current tab,
// selection, open dialogs) lives in the UI components, not here.
struct AppSnapshot {
    std::vector<models::Driver> leaderboard;
    std::vector<models::Lap> laps;
    std::optional<double> session_best_lap_seconds;  // fastest lap across the field
    models::Weather weather;
    models::Session session;
    std::optional<std::string> error_message;
    std::chrono::system_clock::time_point last_updated{};
    bool loading{true};
    bool is_historical{false};      // a past session is selected (not "latest")
    int consecutive_failures{0};    // failed fetches in a row; >=2 shows the banner

    std::vector<models::PitStop> pit_stops;
    std::vector<models::DriverStanding> driver_standings;
    std::vector<models::ConstructorStanding> constructor_standings;
    bool standings_ready{false};  // false until the season aggregation completes
    std::vector<std::pair<float, float>> track_coordinates;
    std::map<int, std::pair<float, float>> car_positions;  // driver_number -> x,y (live only)
    std::vector<models::Session> historical_sessions;
};

class AppState {
public:
    AppState() = default;

    AppSnapshot snapshot() const;
    void replace(AppSnapshot snapshot);
    void set_error(std::string message, int consecutive_failures);
    void set_loading(bool loading);

private:
    mutable std::mutex mutex_;
    AppSnapshot snapshot_;
};

}  // namespace f1dash::core
