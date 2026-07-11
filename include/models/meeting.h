#pragma once

#include "models/session.h"

#include <string>
#include <vector>

namespace f1dash::models {

// A Grand Prix weekend: all sessions sharing a meeting_key, ordered
// chronologically (practice → qualifying → race).
struct Meeting {
    int meeting_key{};
    std::string circuit_short_name;
    std::string country_name;
    std::string date_start;  // earliest session date in the weekend
    std::vector<Session> sessions;
};

}  // namespace f1dash::models
