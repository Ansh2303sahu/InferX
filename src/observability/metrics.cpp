#include "inferx/observability/metrics.hpp"

#include <sstream>

namespace inferx::observability {

void Metrics::record_success(std::chrono::nanoseconds latency) noexcept {
    requests_total_.fetch_add(1, std::memory_order_relaxed);
    successes_total_.fetch_add(1, std::memory_order_relaxed);
    cumulative_latency_ns_.fetch_add(static_cast<std::uint64_t>(latency.count()), std::memory_order_relaxed);
}

void Metrics::record_failure() noexcept {
    requests_total_.fetch_add(1, std::memory_order_relaxed);
    failures_total_.fetch_add(1, std::memory_order_relaxed);
}

void Metrics::record_auth_failure() noexcept {
    authentication_failures_total_.fetch_add(1, std::memory_order_relaxed);
}

void Metrics::record_rate_limit() noexcept {
    rate_limited_total_.fetch_add(1, std::memory_order_relaxed);
}

std::string Metrics::render_prometheus() const {
    const auto requests = requests_total_.load(std::memory_order_relaxed);
    const auto successes = successes_total_.load(std::memory_order_relaxed);
    const auto latency = cumulative_latency_ns_.load(std::memory_order_relaxed);
    std::ostringstream output;
    output << "# TYPE inferx_requests_total counter\n"
           << "inferx_requests_total " << requests << '\n'
           << "# TYPE inferx_successes_total counter\n"
           << "inferx_successes_total " << successes << '\n'
           << "# TYPE inferx_failures_total counter\n"
           << "inferx_failures_total " << failures_total_.load(std::memory_order_relaxed) << '\n'
           << "# TYPE inferx_authentication_failures_total counter\n"
           << "inferx_authentication_failures_total "
           << authentication_failures_total_.load(std::memory_order_relaxed) << '\n'
           << "# TYPE inferx_rate_limited_total counter\n"
           << "inferx_rate_limited_total " << rate_limited_total_.load(std::memory_order_relaxed) << '\n'
           << "# TYPE inferx_inference_latency_seconds_sum counter\n"
           << "inferx_inference_latency_seconds_sum " << static_cast<double>(latency) / 1'000'000'000.0
           << '\n'
           << "# TYPE inferx_inference_latency_seconds_count counter\n"
           << "inferx_inference_latency_seconds_count " << successes << '\n';
    return output.str();
}

} // namespace inferx::observability
