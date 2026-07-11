#include "core/config.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace f1dash::core {
namespace {

std::filesystem::path config_dir() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr && xdg[0] != '\0') {
        return std::filesystem::path{xdg} / "f1dash";
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
        return std::filesystem::path{home} / ".config" / "f1dash";
    }
    return std::filesystem::path{".config"} / "f1dash";
}

std::filesystem::path config_file() {
    return config_dir() / "config.json";
}

}  // namespace

Config load_config() {
    Config config;
    try {
        std::ifstream in{config_file()};
        if (!in) {
            return config;
        }
        const auto json = nlohmann::json::parse(in);
        config.refresh_interval_seconds =
            std::clamp(json.value("refresh_interval_seconds", config.refresh_interval_seconds), 1, 10);
        config.show_weather = json.value("show_weather", config.show_weather);
        config.show_comparison = json.value("show_comparison", config.show_comparison);
        config.show_session_info = json.value("show_session_info", config.show_session_info);
        config.col_gap = json.value("col_gap", config.col_gap);
        config.col_interval = json.value("col_interval", config.col_interval);
        config.col_last_lap = json.value("col_last_lap", config.col_last_lap);
        config.col_best_lap = json.value("col_best_lap", config.col_best_lap);
        config.col_tyre = json.value("col_tyre", config.col_tyre);
    } catch (...) {
        return Config{};  // malformed: silently fall back to defaults
    }
    return config;
}

void save_config(const Config& config) {
    try {
        std::error_code ec;
        std::filesystem::create_directories(config_dir(), ec);

        nlohmann::json json;
        json["refresh_interval_seconds"] = config.refresh_interval_seconds;
        json["show_weather"] = config.show_weather;
        json["show_comparison"] = config.show_comparison;
        json["show_session_info"] = config.show_session_info;
        json["col_gap"] = config.col_gap;
        json["col_interval"] = config.col_interval;
        json["col_last_lap"] = config.col_last_lap;
        json["col_best_lap"] = config.col_best_lap;
        json["col_tyre"] = config.col_tyre;

        const auto final_path = config_file();
        const auto tmp_path = final_path.string() + ".tmp";
        {
            std::ofstream out{tmp_path, std::ios::trunc};
            if (!out) {
                return;
            }
            out << json.dump(2);
        }
        std::filesystem::rename(tmp_path, final_path, ec);  // atomic replace
    } catch (...) {
        // best-effort; ignore
    }
}

}  // namespace f1dash::core
