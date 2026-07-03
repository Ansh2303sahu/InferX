#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>

namespace inferx::observability {

class Metrics {
  public:
    void record_success(std::chrono::nanoseconds latency) noexcept;
    void record_failure() noexcept;
    void record_auth_failure() noexcept;
    void record_rate_limit() noexcept;
    [[nodiscard]] std::string render_prometheus() const;

  private:
    std::atomic<std::uint64_t> requests_total_{0};
    std::atomic<std::uint64_t> successes_total_{0};
    std::atomic<std::uint64_t> failures_total_{0};
    std::atomic<std::uint64_t> authentication_failures_total_{0};
    std::atomic<std::uint64_t> rate_limited_total_{0};
    std::atomic<std::uint64_t> cumulative_latency_ns_{0};
};

} // namespace inferx::observability
