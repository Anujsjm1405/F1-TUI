#pragma once

#include "api/api_client.h"
#include "core/app_state.h"
#include "core/config.h"
#include "parser/openf1_parser.h"

#include <atomic>
#include <chrono>
#include <deque>
#include <initializer_list>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace f1dash::app {

// The network thread runs a budget-aware fetch scheduler instead of a fixed
// refresh cycle: every OpenF1 request is a Job with a per-endpoint cadence,
// and all requests draw from a shared budget (sliding 60s window + minimum
// spacing) so free-tier compliance (3 req/s, 30 req/min) is structural.
// Historical sessions are immutable: every job runs once, then never again.
class App {
public:
    App();
    int run();

private:
    enum class Endpoint {
        SessionsList,   // /sessions?session_type=Race — selector list, once per run
        Drivers,        // static per session
        Sessions,       // session info; re-polled slowly on "latest" to catch rollover
        Weather,
        Stints,
        Pit,
        Laps,
        Position,
        Intervals,      // hottest data: the GAP column
        Location,       // track outline, static per session
        LiveLocation,   // all cars' latest x,y (live sessions only), for dots
    };

    struct Job {
        Endpoint endpoint;
        std::chrono::seconds live_period;                   // 0 => fetch once per session
        std::chrono::steady_clock::time_point next_due{};  // default-init: due immediately
        int failures{0};                                    // consecutive; 3+ parks the job
    };

    bool network_pass(std::stop_token stop_token);
    bool execute_job(Job& job, const std::string& session_key);
    bool publish_snapshot(const std::string& session_key);
    [[nodiscard]] std::optional<std::string> first_driver_number() const;
    [[nodiscard]] std::optional<std::string> session_start_iso() const;
    void maybe_queue_standings();
    bool fetch_next_standings();
    void compute_standings();
    void handle_session_change(const std::string& session_key);
    void detect_session_rollover(const std::string& sessions_body);
    void mark_due(std::initializer_list<Endpoint> endpoints);
    void mark_all_due();
    void wait_for_budget(std::stop_token stop_token);
    void log_request(const std::string& endpoint_path);
    [[nodiscard]] std::string current_session_key();
    void select_session(std::string session_key);
    [[nodiscard]] core::Config get_config();
    void update_config(core::Config config);

    api::ApiClient api_client_;
    parser::OpenF1Parser parser_;
    core::AppState state_;
    std::mutex config_mutex_;
    core::Config config_;  // guarded by config_mutex_ (read/written by the UI thread)
    std::atomic_bool refresh_requested_{true};
    std::atomic_int refresh_interval_s_{2};  // hot-path cadence base, read by the network thread

    // Written by the UI thread (session selector), read by the network thread.
    std::mutex session_key_mutex_;
    std::string selected_session_key_{"latest"};

    // Everything below is network-thread-only.
    std::vector<Job> jobs_;
    std::map<Endpoint, std::string> bodies_;  // latest raw JSON per endpoint
    std::deque<std::chrono::steady_clock::time_point> request_times_;  // sliding minute window
    std::chrono::steady_clock::time_point last_request_{};
    std::chrono::steady_clock::time_point cooldown_until_{};  // hard pause after a 429
    std::chrono::steady_clock::time_point throttle_until_{};  // doubled cadences after a 429
    bool session_idle_{false};  // recent-window intervals probe found no fresh data
    int consecutive_failures_{0};  // real fetch failures in a row; drives the banner
    std::string active_session_key_{};
    int live_session_key_seen_{0};
    std::vector<models::Session> historical_sessions_;
    std::vector<std::pair<float, float>> track_coordinates_;
    std::map<int, std::pair<float, float>> car_positions_;  // live dots
    std::vector<models::PitStop> pit_stops_;
    std::string request_log_path_;  // from F1DASH_REQUEST_LOG, empty = off

    // Season standings aggregation (background, budget-paced, once per run).
    std::deque<std::string> standings_queue_;  // session keys still to fetch
    bool standings_queued_{false};
    bool standings_ready_{false};
    std::map<int, int> driver_points_;             // driver_number -> season points
    std::map<std::string, int> constructor_points_;  // team_name -> season points
    std::map<int, models::Driver> driver_directory_;  // driver_number -> identity/colour
    std::vector<models::DriverStanding> driver_standings_;
    std::vector<models::ConstructorStanding> constructor_standings_;
};

}  // namespace f1dash::app
