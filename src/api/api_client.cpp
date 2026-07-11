#include "api/api_client.h"

#include <curl/curl.h>
#include <fmt/format.h>

#include <memory>
#include <stdexcept>
#include <utility>

namespace f1dash::api {

struct ApiClient::CurlRuntime {
    CurlRuntime() {
        const auto result = curl_global_init(CURL_GLOBAL_DEFAULT);
        if (result != CURLE_OK) {
            throw std::runtime_error{"Failed to initialize libcurl"};
        }
    }

    ~CurlRuntime() {
        curl_global_cleanup();
    }
};

namespace {

std::size_t write_body(char* ptr, std::size_t size, std::size_t nmemb, void* userdata) {
    auto* body = static_cast<std::string*>(userdata);
    body->append(ptr, size * nmemb);
    return size * nmemb;
}

struct CurlDeleter {
    void operator()(CURL* handle) const {
        curl_easy_cleanup(handle);
    }
};

using CurlHandle = std::unique_ptr<CURL, CurlDeleter>;

}  // namespace

ApiClient::ApiClient(std::string base_url, std::chrono::seconds timeout)
    : base_url_{std::move(base_url)},
      timeout_{timeout},
      curl_runtime_{std::make_unique<CurlRuntime>()} {}

ApiClient::~ApiClient() = default;

ApiClient::ApiClient(ApiClient&&) noexcept = default;

ApiClient& ApiClient::operator=(ApiClient&&) noexcept = default;

ApiResponse ApiClient::get(const std::string& endpoint,
                           const std::map<std::string, std::string>& query,
                           std::optional<std::chrono::seconds> timeout_override) const {
    CurlHandle curl{curl_easy_init()};
    if (!curl) {
        throw std::runtime_error{"Failed to create libcurl easy handle"};
    }

    std::string response_body;
    const auto url = build_url(endpoint, query);
    const auto timeout = timeout_override.value_or(timeout_);

    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, static_cast<long>(timeout.count()));
    curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_body);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response_body);
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "f1dash/1.0");

    const auto result = curl_easy_perform(curl.get());
    if (result != CURLE_OK) {
        throw std::runtime_error{fmt::format("Network request failed: {}", curl_easy_strerror(result))};
    }

    long status_code = 0;
    curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &status_code);
    if (status_code == 429) {
        throw std::runtime_error{"OpenF1 rate limit hit (HTTP 429)"};
    }
    if (status_code < 200 || status_code >= 300) {
        throw std::runtime_error{fmt::format("OpenF1 returned HTTP {}", status_code)};
    }

    if (response_body.empty()) {
        throw std::runtime_error{"OpenF1 returned an empty response"};
    }

    return ApiResponse{.status_code = status_code, .body = std::move(response_body)};
}

std::string ApiClient::build_url(const std::string& endpoint,
                                 const std::map<std::string, std::string>& query) const {
    CurlHandle curl{curl_easy_init()};
    if (!curl) {
        throw std::runtime_error{"Failed to create libcurl easy handle for URL encoding"};
    }

    std::string url = base_url_;
    if (!endpoint.empty() && endpoint.front() != '/') {
        url += '/';
    }
    url += endpoint;

    bool first = true;
    for (const auto& [key, value] : query) {
        char* escaped_key = curl_easy_escape(curl.get(), key.c_str(), static_cast<int>(key.size()));
        char* escaped = curl_easy_escape(curl.get(), value.c_str(), static_cast<int>(value.size()));
        if (escaped_key == nullptr || escaped == nullptr) {
            curl_free(escaped_key);
            curl_free(escaped);
            throw std::runtime_error{"Failed to URL-encode query parameter"};
        }
        url += first ? '?' : '&';
        url += escaped_key;  // comparison keys like "date>" need encoding too
        url += '=';
        url += escaped;
        curl_free(escaped_key);
        curl_free(escaped);
        first = false;
    }

    return url;
}

}  // namespace f1dash::api
