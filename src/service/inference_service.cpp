#include "inferx/service/inference_service.hpp"

namespace inferx {

Result<InferenceResponse> InferenceService::predict(InferenceRequest request) const {
    const auto started_at = std::chrono::steady_clock::now();
    if (request.request_id.empty()) {
        return fail(ErrorCode::invalid_argument, "request ID is required");
    }
    if (started_at > request.deadline) {
        metrics_.record_failure();
        audit_.log("inference_rejected", request.tenant_id, request.request_id, "deadline exceeded");
        return fail(ErrorCode::resource_limit, "request deadline exceeded");
    }
    if (!keys_.authenticate(request.tenant_id, request.api_key)) {
        metrics_.record_failure();
        metrics_.record_auth_failure();
        audit_.log("authentication_failed", request.tenant_id, request.request_id);
        return fail(ErrorCode::authentication_failed, "invalid tenant API key");
    }
    if (!rate_limiter_.allow(request.tenant_id)) {
        metrics_.record_failure();
        metrics_.record_rate_limit();
        audit_.log("rate_limited", request.tenant_id, request.request_id);
        return fail(ErrorCode::rate_limited, "tenant request rate exceeded");
    }

    auto model = registry_.get_active(request.tenant_id, request.model_name);
    if (!model) {
        metrics_.record_failure();
        audit_.log("model_not_found", request.tenant_id, request.request_id, request.model_name);
        return std::unexpected(model.error());
    }

    auto outputs = executor_.execute(*(*model)->graph, request.inputs);
    if (!outputs) {
        metrics_.record_failure();
        audit_.log("inference_failed", request.tenant_id, request.request_id, outputs.error().message);
        return std::unexpected(outputs.error());
    }

    const auto latency = std::chrono::steady_clock::now() - started_at;
    metrics_.record_success(std::chrono::duration_cast<std::chrono::nanoseconds>(latency));
    audit_.log("inference_completed", request.tenant_id, request.request_id, (*model)->version);

    return InferenceResponse{.request_id = std::move(request.request_id),
                             .model_version = (*model)->version,
                             .outputs = std::move(*outputs),
                             .latency = std::chrono::duration_cast<std::chrono::nanoseconds>(latency)};
}

} // namespace inferx
