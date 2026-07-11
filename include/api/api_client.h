#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace f1dash::api {

struct ApiResponse {
    long status_code{};
    std::string body;
};

class ApiClient {
public:
    explicit ApiClient(std::string base_url = "https://api.openf1.org/v1",
                       std::chrono::seconds timeout = std::chrono::seconds{8});
    ~ApiClient();

    ApiClient(const ApiClient&) = delete;
    ApiClient& operator=(const ApiClient&) = delete;
    ApiClient(ApiClient&&) noexcept;
    ApiClient& operator=(ApiClient&&) noexcept;

    [[nodiscard]] ApiResponse get(const std::string& endpoint,
                                  const std::map<std::string, std::string>& query,
                                  std::optional<std::chrono::seconds> timeout_override = std::nullopt) const;

private:
    [[nodiscard]] std::string build_url(const std::string& endpoint,
                                        const std::map<std::string, std::string>& query) const;

    std::string base_url_;
    std::chrono::seconds timeout_;

    struct CurlRuntime;
    std::unique_ptr<CurlRuntime> curl_runtime_;
};

}  // namespace f1dash::api
