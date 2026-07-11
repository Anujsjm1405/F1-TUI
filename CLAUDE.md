# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

`f1dash` is a btop-inspired Formula 1 terminal dashboard (C++20) that renders live timing from the [OpenF1 API](https://api.openf1.org/v1). Stack: FTXUI (terminal UI), libcurl (HTTP), nlohmann/json (parsing), fmt (formatting).

## Build & run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/f1dash                    # requires network access to api.openf1.org
```

- FTXUI is fetched at configure time via `FetchContent` (pinned to `v5.0.0`); CURL, fmt, and nlohmann_json must be installed system-wide (see README for apt/pacman packages).
- `-DF1DASH_WARNINGS_AS_ERRORS=ON` promotes warnings to errors. The build always compiles with `-Wall -Wextra -Wpedantic`.
- There is **no test or lint infrastructure** despite the README roadmap mentioning tests. Verify changes by building and running the binary.

## Architecture

Strict unidirectional data flow across two threads:

```
OpenF1 API → ApiClient → OpenF1Parser → AppState → MainComponent → Components/Widgets → FTXUI
```

Everything lives under namespace `f1dash::` with sub-namespaces `app`, `api`, `core`, `models`, `parser`, `ui`, `ui::widgets`. Headers are in `include/`, sources mirror them in `src/`; includes are rooted at `include/` (e.g. `#include "app/app.h"`).

**Threading model** (`src/app/app.cpp`) — this is the crux of the design:
- The FTXUI `ScreenInteractive` event loop runs on the **main thread**.
- A single `std::jthread` network worker runs `network_pass()` repeatedly: a **budget-aware fetch scheduler**, not a fixed refresh cycle. Every OpenF1 endpoint is a `Job` with a per-endpoint cadence (intervals 6s, position 12s, laps 15s, pit/stints/weather 60s, sessions 300s for rollover detection; drivers/location/session-list once). All requests draw from a shared budget — a sliding 60s window capped at `k_minute_budget` (28) plus `k_request_spacing` (350ms) — so OpenF1 free-tier compliance (3 req/s, 30 req/min) is **structural**, not reactive. A 429 still triggers a 60s cooldown and doubles cadences for 5 minutes.
- **Idle detection**: `/intervals` is fetched in full once per session (longer timeout — a finished race's history is ~4MB), then refreshed via a recent-time window. OpenF1 answers zero-match queries with **HTTP 404 "No results found."** — the scheduler treats that as "session idle": intervals probes at 60s, position/laps slow to 120s, and everything re-accelerates the moment a probe finds fresh data. The track outline (`/location`) is one driver over a 2-minute window 10 minutes after session start; the API rejects the undocumented `limit` filter. Live driver dots use a separate `LiveLocation` job — all cars over a 5s recent window, every 12s, **only** while the session is `"latest"` and not idle; historical/idle sessions clear the dots and show outline only.
- **Historical sessions are immutable**: when the session key isn't `"latest"`, every job runs once and then never again (steady state = 0 req/min). Manual refresh (`r`) marks jobs due again but stays budget-gated, so it cannot hammer the API.
- Raw endpoint bodies are cached in `bodies_`; after any fetch, the full `AppSnapshot` is re-parsed from the cached bodies (`publish_snapshot()`), keeping `OpenF1Parser::parse_snapshot()`'s all-7-bodies signature untouched. Publishing is gated only on the **driver list** (the anchor); missing endpoints parse as empty arrays. This matters because some sessions (practice, qualifying) legitimately lack `/position` or `/intervals` — requiring all bodies would leave those sessions never displaying.
- `core::AppState` is the **single source of shared truth**: one mutex-protected `AppSnapshot` of pure data. The network thread publishes via `replace()`; the UI thread reads a copy via `snapshot()` once per frame (in `MainComponent::Render()`).
- The only other cross-thread state is `refresh_requested_` (atomic) and `selected_session_key_` (mutex-guarded string, written by the UI via the `select_session` callback, read by `network_pass()`).
- **Transient UI state never crosses threads and never enters the snapshot**: current tab, panel focus, driver selection, scroll offsets, and open dialogs live inside the `ui` components. Derived views (comparison panel, selected driver's laps) are computed on the UI thread per frame via the pure functions in `core/derived.h` — do not reintroduce UI fields into `AppSnapshot` or mutate the snapshot from the UI thread.
- Test/debug env vars: `F1DASH_REQUEST_LOG=/path` logs every request (`epoch_ms endpoint`) for budget verification; `F1DASH_API_BASE=http://host:port` overrides the OpenF1 base URL (point at an unreachable host to exercise the connection-loss banner); `F1DASH_SESSION=<key>` starts on a specific session (e.g. a past race to see the HISTORICAL badge without navigating the selector).

**Layer responsibilities:**
- `api::ApiClient` — libcurl wrapper. One easy handle per `get()` call; RAII `CurlRuntime` owns global init/cleanup. Throws `std::runtime_error` on network failure, non-2xx status, or empty body. Query values are URL-encoded via `curl_easy_escape`.
- `parser::OpenF1Parser` — pure JSON→domain-model transformation, no IO. `parse_snapshot()` takes **7 raw endpoint bodies** (drivers, positions, weather, sessions, laps, intervals, stints) and merges them into an `AppSnapshot`, keying everything by `driver_number` into a `std::map`. Helpers `optional_number`/`optional_string` tolerate nulls, missing keys, and numeric-string values (OpenF1 sends both). Separate methods parse pit stops, track location coordinates, and the historical session list.
- `ui::MainComponent` (`src/ui/components/main_component.cpp`) — the composition root: an `ftxui::ComponentBase` that owns all transient UI state, refreshes its snapshot copy at the start of every `Render()`, owns the three-tab switch (0 Live Timing, 1 Analytics, 2 Standings), handles global keys in `OnEvent()`, and routes remaining events to the interactive children. It talks back to `App` only through the `Callbacks` struct (quit / refresh_now / select_session).
- Interactive panels are `ftxui::ComponentBase` subclasses in `ui/components/` (`TabBarComponent`, `LeaderboardComponent`, `AnalyticsComponent`, `SessionSelectorComponent`). They own their scroll/hover state and implement mouse support via `reflect(box)` hit-testing in `Render()` + `Box::Contain` checks in `OnEvent()`. The `SessionSelectorComponent` is a two-level modal (GP weekend → session); it owns Esc (step back a level, then close), so `MainComponent::OnEvent` routes **all** input except the quit key to it while open — do not add global key handlers ahead of that routing or they will shadow the modal.
- Render-only panels stay as **pure widgets** (`ui::widgets::*`) — they take model structs and return `ftxui::Element`, never doing IO or holding state.
- Shared color scheme lives in `ui::theme` (`include/ui/theme.h`): `team_color(hex)`, `tyre_color`/`tyre_label(compound)`. Use it instead of re-deriving colors in a component — the standings tables and circuit-map dots are meant to reuse it.

**`AppSnapshot`** (`include/core/app_state.h`) is the pure-data DTO published by the network thread: leaderboard, laps, weather, session, standings, pit stops, track coordinates, historical sessions, error/loading flags. No UI state.

## Things to know before editing

- **Standings are aggregated live, once per run.** On startup the network thread queues every current-year Race/Sprint session (`maybe_queue_standings`) and fetches each `/session_result` from spare budget (`fetch_next_standings`, only when no live/session job is due), summing points per driver and per constructor. `driver_directory_` (built from each published leaderboard) maps driver numbers to names/teams/colours. Until it finishes, `AppSnapshot::standings_ready` is false and the tab shows a loading notice — there are no hardcoded standings anymore.
- **Session selection:** `selected_session_key_` defaults to `"latest"`. Switching sessions clears the body cache and marks all jobs due (except the global race list and, on manual refresh, the static track outline); the ~10-request reload is paced by the same budget.
- **Adding a panel** requires three coordinated changes: create it under `include/ui/widgets/<name>/` (render-only) or `include/ui/components/` (interactive, subclass `ftxui::ComponentBase`) plus the mirrored `src/` file, add the `.cpp` to the `add_executable` list in `CMakeLists.txt`, and wire it into `ui::MainComponent` (member + `Render()` composition + event routing in `OnEvent()` if interactive).
- **User config** lives in `core::config` (`include/core/config.h`): a small JSON file at `$XDG_CONFIG_HOME/f1dash/config.json` (or `~/.config`) holding what the options menu edits — `refresh_interval_seconds`, live-panel visibility (weather/comparison/session-info), and leaderboard column toggles (gap/interval/last-lap/best-lap/tyre; position and driver are always shown). Loaded in `App()`, written atomically (temp + rename) on change; missing/malformed → silent defaults. `App` owns the `Config` behind `config_mutex_` and exposes `get_config()`/`update_config()` to the UI (both UI-thread); the refresh interval is mirrored into the `refresh_interval_s_` atomic that the network thread reads to drive the hot-path cadences (intervals = interval, position = 2×, laps = 2.5×), with the budget gate still capping the effective rate.
- **Input handling** starts in `MainComponent::OnEvent()`: `q` quit, `r` refresh now, `s` session selector, `o` options, `h`/`?` help overlay, `Esc` close dialog, `1/2/3` switch tabs, `Tab` cycle panel focus. It then routes mouse events to the interactive components (footer, tab bar, leaderboard/analytics — which hit-test their reflected boxes) and keyboard events to the focused panel. Key bindings are declared once in `ui::keymap` (`include/ui/keymap.h`) and consumed by both the help overlay (`ui::help_overlay`) and the clickable `FooterComponent` — keep `keymap` and `MainComponent::OnEvent` in sync (the keymap documents bindings; OnEvent implements them).
- **Running the binary on this machine**: miniconda's `LD_LIBRARY_PATH` shadows the system `libstdc++` and breaks the freshly built binary; launch with `LD_LIBRARY_PATH=/usr/lib ./build/f1dash` if you hit `GLIBCXX_... not found`.
