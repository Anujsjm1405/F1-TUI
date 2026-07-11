#pragma once

#include <optional>
#include <string>

namespace f1dash::models {

struct Driver {
    int driver_number{};
    std::string broadcast_name;
    std::string full_name;
    std::string name_acronym;
    std::string team_name;
    std::string team_colour;
    std::string country_code;
    std::optional<int> position;
    std::optional<int> positions_gained;  // start position - current; >0 = gained places
    std::optional<double> gap_to_leader;
    std::optional<double> interval_to_ahead;
    std::optional<double> last_lap_seconds;
    std::optional<double> best_lap_seconds;
    std::optional<std::string> tyre_compound;
};

}  // namespace f1dash::models

