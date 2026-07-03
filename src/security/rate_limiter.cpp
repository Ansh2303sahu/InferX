#include "inferx/security/rate_limiter.hpp"

#include <algorithm>

namespace inferx::security {

RateLimiter::RateLimiter(double requests_per_second, double burst_capacity)
    : requests_per_second_(std::max(0.01, requests_per_second)),
      burst_capacity_(std::max(1.0, burst_capacity)) {}

bool RateLimiter::allow(std::string_view tenant_id) {
    const auto now = std::chrono::steady_clock::now();
    std::lock_guard lock(mutex_);
    auto [iterator, inserted] = buckets_.try_emplace(std::string(tenant_id));
    auto &bucket = iterator->second;
    if (inserted) {
        bucket.tokens = burst_capacity_;
        bucket.updated_at = now;
    }
    const std::chrono::duration<double> elapsed = now - bucket.updated_at;
    bucket.tokens = std::min(burst_capacity_, bucket.tokens + elapsed.count() * requests_per_second_);
    bucket.updated_at = now;
    if (bucket.tokens < 1.0)
        return false;
    bucket.tokens -= 1.0;
    return true;
}

} // namespace inferx::security
