#include "core/app_state.h"

#include <utility>

namespace f1dash::core {

AppSnapshot AppState::snapshot() const {
    const std::lock_guard lock{mutex_};
    return snapshot_;
}

void AppState::replace(AppSnapshot snapshot) {
    const std::lock_guard lock{mutex_};
    snapshot_ = std::move(snapshot);
}

void AppState::set_error(std::string message, int consecutive_failures) {
    const std::lock_guard lock{mutex_};
    snapshot_.error_message = std::move(message);
    snapshot_.consecutive_failures = consecutive_failures;
    snapshot_.loading = false;
}

void AppState::set_loading(bool loading) {
    const std::lock_guard lock{mutex_};
    snapshot_.loading = loading;
}

}  // namespace f1dash::core

