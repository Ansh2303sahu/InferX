#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

namespace inferx::security {

class RateLimiter {
  public:
    RateLimiter(double requests_per_second, double burst_capacity);
    bool allow(std::string_view tenant_id);

  private:
    struct Bucket {
        double tokens{0.0};
        std::chrono::steady_clock::time_point updated_at{std::chrono::steady_clock::now()};
    };

    double requests_per_second_;
    double burst_capacity_;
    std::mutex mutex_;
    std::unordered_map<std::string, Bucket> buckets_;
};

} // namespace inferx::security
