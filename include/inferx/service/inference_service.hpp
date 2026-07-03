#pragma once

#include "inferx/graph/executor.hpp"
#include "inferx/model/model_registry.hpp"
#include "inferx/observability/audit_logger.hpp"
#include "inferx/observability/metrics.hpp"
#include "inferx/security/api_key_store.hpp"
#include "inferx/security/rate_limiter.hpp"

#include <chrono>
#include <string>

namespace inferx {

struct InferenceRequest {
    std::string request_id;
    std::string tenant_id;
    std::string api_key;
    std::string model_name;
    TensorMap inputs;
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::now() +
                                                   std::chrono::seconds(30)};
};

struct InferenceResponse {
    std::string request_id;
    std::string model_version;
    TensorMap outputs;
    std::chrono::nanoseconds latency{};
};

class InferenceService {
  public:
    InferenceService(ModelRegistry &registry, security::ApiKeyStore &keys,
                     security::RateLimiter &rate_limiter, observability::Metrics &metrics,
                     observability::AuditLogger &audit)
        : registry_(registry), keys_(keys), rate_limiter_(rate_limiter), metrics_(metrics), audit_(audit) {}

    Result<InferenceResponse> predict(InferenceRequest request) const;

  private:
    ModelRegistry &registry_;
    security::ApiKeyStore &keys_;
    security::RateLimiter &rate_limiter_;
    observability::Metrics &metrics_;
    observability::AuditLogger &audit_;
    GraphExecutor executor_;
};

} // namespace inferx
