#pragma once

#include "core/app_state.h"

#include <string>

namespace f1dash::parser {

class OpenF1Parser {
public:
    [[nodiscard]] core::AppSnapshot parse_snapshot(const std::string& drivers_json,
                                                   const std::string& positions_json,
                                                   const std::string& weather_json,
                                                   const std::string& sessions_json,
                                                   const std::string& laps_json,
                                                   const std::string& intervals_json,
                                                   const std::string& stints_json) const;

    [[nodiscard]] std::vector<models::PitStop> parse_pit_stops(const std::string& pit_json, const std::vector<models::Driver>& leaderboard) const;
    [[nodiscard]] std::vector<std::pair<float, float>> parse_location(const std::string& location_json) const;
    // Latest x,y per driver from a recent-window /location response (live dots).
    [[nodiscard]] std::map<int, std::pair<float, float>> parse_car_positions(const std::string& location_json) const;
    [[nodiscard]] std::vector<models::Session> parse_sessions(const std::string& sessions_json) const;
};

}  // namespace f1dash::parser

