cmake_minimum_required(VERSION 3.20)

project(F1Dashboard
    VERSION 1.0.0
    DESCRIPTION "A btop-inspired Formula 1 terminal dashboard powered by OpenF1"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(F1DASH_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(CURL REQUIRED)
find_package(fmt REQUIRED)
find_package(nlohmann_json REQUIRED)

include(FetchContent)
FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

add_executable(f1dash
    src/main.cpp
    src/app/app.cpp
    src/api/api_client.cpp
    src/core/app_state.cpp
    src/core/config.cpp
    src/core/derived.cpp
    src/models/time_utils.cpp
    src/parser/openf1_parser.cpp
    src/ui/components/analytics_component.cpp
    src/ui/components/footer_component.cpp
    src/ui/components/leaderboard_component.cpp
    src/ui/components/main_component.cpp
    src/ui/components/options_component.cpp
    src/ui/components/session_selector_component.cpp
    src/ui/components/standings_component.cpp
    src/ui/components/tab_bar_component.cpp
    src/ui/help_overlay.cpp
    src/ui/keymap.cpp
    src/ui/theme.cpp
    src/ui/widgets/comparison/comparison_widget.cpp
    src/ui/widgets/header/header_widget.cpp
    src/ui/widgets/weather/weather_widget.cpp)

target_include_directories(f1dash PRIVATE include)

target_link_libraries(f1dash
    PRIVATE
        CURL::libcurl
        fmt::fmt
        nlohmann_json::nlohmann_json
        ftxui::screen
        ftxui::dom
        ftxui::component)

if (MSVC)
    target_compile_options(f1dash PRIVATE /W4)
else()
    target_compile_options(f1dash PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (F1DASH_WARNINGS_AS_ERRORS)
    if (MSVC)
        target_compile_options(f1dash PRIVATE /WX)
    else()
        target_compile_options(f1dash PRIVATE -Werror)
    endif()
endif()

install(TARGETS f1dash RUNTIME DESTINATION bin)

