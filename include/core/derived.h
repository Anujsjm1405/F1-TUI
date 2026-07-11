#pragma once

#include "core/app_state.h"
#include "models/comparison.h"
#include "models/meeting.h"
#include "models/session.h"

#include <string>
#include <vector>

namespace f1dash::core {

// Pure derivations computed on the UI thread from a snapshot plus the local
// driver selection. These replace the old pattern of mutating the shared
// snapshot when the selection changed.

[[nodiscard]] int clamp_driver_index(const AppSnapshot& snapshot, int index);

[[nodiscard]] models::Comparison derive_comparison(const AppSnapshot& snapshot,
                                                   int selected_driver_index);

[[nodiscard]] std::vector<models::Lap> derive_driver_laps(const AppSnapshot& snapshot,
                                                          int selected_driver_index);

// Group sessions into Grand Prix weekends for the two-level selector. Sessions
// starting after now_iso (an "YYYY-MM-DDTHH:MM:SS" UTC cutoff) are dropped as
// not-yet-run; weekends are returned newest-first, each weekend's sessions
// chronological.
[[nodiscard]] std::vector<models::Meeting> group_sessions_by_meeting(
    const std::vector<models::Session>& sessions, const std::string& now_iso);

}  // namespace f1dash::core
