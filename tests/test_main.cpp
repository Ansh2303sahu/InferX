#include "inferx/concurrency/thread_pool.hpp"
#include "inferx/graph/executor.hpp"
#include "inferx/model/model_loader.hpp"
#include "inferx/model/model_registry.hpp"
#include "inferx/observability/audit_logger.hpp"
#include "inferx/observability/metrics.hpp"
#include "inferx/operators/kernels.hpp"
#include "inferx/security/api_key_store.hpp"
#include "inferx/security/rate_limiter.hpp"
#include "inferx/service/inference_service.hpp"
#include "inferx/tensor/memory_arena.hpp"

#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct TestFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void require(bool condition, const std::string &message) {
    if (!condition)
        throw TestFailure(message);
}

void test_shape_and_tensor() {
    auto shape = inferx::Shape::create({2, 3});
    require(shape.has_value(), "shape creation failed");
    require(shape->element_count() == 6, "incorrect element count");
    const std::array<float, 6> values{1, 2, 3, 4, 5, 6};
    auto tensor = inferx::Tensor::from_values<float>(*shape, values);
    require(tensor.has_value(), "tensor creation failed");
    auto data = tensor->data<float>();
    require(data.has_value() && (*data)[5] == 6.0F, "tensor data mismatch");
    auto reshaped_shape = inferx::Shape::create({3, 2});
    auto reshaped = tensor->reshape(*reshaped_shape);
    require(reshaped.has_value() && reshaped->shape() == *reshaped_shape, "reshape failed");
}

void test_resource_limit() {
    inferx::ResourceLimits limits;
    limits.max_tensor_bytes = 8;
    auto shape = inferx::Shape::create({3});
    auto tensor = inferx::Tensor::create(*shape, inferx::DataType::float32, limits);
    require(!tensor && tensor.error().code == inferx::ErrorCode::resource_limit,
            "tensor byte limit not enforced");
}

void test_operators() {
    auto vector_shape = inferx::Shape::create({2});
    const std::array<float, 2> a_values{-1.0F, 2.0F};
    const std::array<float, 2> b_values{3.0F, 4.0F};
    auto a = inferx::Tensor::from_values<float>(*vector_shape, a_values);
    auto b = inferx::Tensor::from_values<float>(*vector_shape, b_values);
    auto sum = inferx::ops::add(*a, *b);
    auto relu = inferx::ops::relu(*a);
    require(sum.has_value() && relu.has_value(), "elementwise operator failed");
    require((*sum->data<float>())[0] == 2.0F && (*relu->data<float>())[0] == 0.0F,
            "operator output mismatch");

    auto left_shape = inferx::Shape::create({1, 3});
    auto right_shape = inferx::Shape::create({3, 2});
    const std::array<float, 3> left_values{1, 2, 3};
    const std::array<float, 6> right_values{1, 0, 0, 1, 1, 1};
    auto left = inferx::Tensor::from_values<float>(*left_shape, left_values);
    auto right = inferx::Tensor::from_values<float>(*right_shape, right_values);
    auto product = inferx::ops::matmul(*left, *right);
    require(product.has_value(), "matmul failed");
    auto product_data = product->data<float>();
    require(std::fabs((*product_data)[0] - 4.0F) < 1e-6F && std::fabs((*product_data)[1] - 5.0F) < 1e-6F,
            "matmul output mismatch");
}

void test_model_loader_and_executor() {
    const std::filesystem::path model_path = std::filesystem::path(INFERX_SOURCE_DIR) / "models/demo.ifx";
    inferx::ModelLoader loader;
    auto model = loader.load(model_path);
    require(model.has_value(), "model loader failed: " + (model ? std::string{} : model.error().message));
    require((*model)->source_digest.size() == 64, "SHA-256 digest missing");

    auto shape = inferx::Shape::create({1, 3});
    const std::array<float, 3> values{1, 2, -1};
    auto input = inferx::Tensor::from_values<float>(*shape, values);
    inferx::GraphExecutor executor;
    auto result = executor.execute(*(*model)->graph, {{"x", *input}});
    require(result.has_value(), "graph execution failed");
    auto output = result->at("probabilities").data<float>();
    require(output.has_value() && output->size() == 2, "model output missing");
    require(std::fabs((*output)[0] + (*output)[1] - 1.0F) < 1e-5F, "softmax output does not sum to one");
}

void test_tenant_isolation_and_service() {
    const auto model_path = std::filesystem::path(INFERX_SOURCE_DIR) / "models/demo.ifx";
    inferx::ModelLoader loader;
    auto model = loader.load(model_path);
    require(model.has_value(), "service test model load failed");

    inferx::ModelRegistry registry;
    require(registry.register_model("tenant-a", *model).has_value(), "model registration failed");
    require(!registry.get_active("tenant-b", (*model)->name), "cross-tenant model access was allowed");

    inferx::security::ApiKeyStore keys;
    auto key = keys.issue("tenant-a", "test");
    require(key.has_value(), "API key issue failed");
    require(keys.authenticate("tenant-a", key->plaintext_key), "API key authentication failed");
    require(!keys.authenticate("tenant-b", key->plaintext_key), "API key crossed tenant boundary");

    inferx::security::RateLimiter limiter(1000.0, 10.0);
    inferx::observability::Metrics metrics;
    std::ostringstream audit_output;
    inferx::observability::AuditLogger audit(audit_output);
    inferx::InferenceService service(registry, keys, limiter, metrics, audit);

    auto shape = inferx::Shape::create({1, 3});
    const std::array<float, 3> values{1, 2, -1};
    auto input = inferx::Tensor::from_values<float>(*shape, values);
    inferx::InferenceRequest request{.request_id = "test-1",
                                     .tenant_id = "tenant-a",
                                     .api_key = key->plaintext_key,
                                     .model_name = (*model)->name,
                                     .inputs = {{"x", *input}}};
    auto response = service.predict(std::move(request));
    require(response.has_value() && response->model_version == "1.0.0", "secured inference failed");
    require(audit_output.str().find("inference_completed") != std::string::npos, "audit event missing");
    require(metrics.render_prometheus().find("inferx_requests_total 1") != std::string::npos,
            "metrics missing");
}

void test_memory_arena_and_thread_pool() {
    auto arena = inferx::MemoryArena::create(256);
    require(arena.has_value(), "arena creation failed");
    auto first = arena->allocate(64);
    auto second = arena->allocate(64, 32);
    require(first.has_value() && second.has_value() && arena->used() <= 256, "arena allocation failed");

    inferx::concurrency::ThreadPool pool(2, 4);
    auto future = pool.submit([] { return 42; });
    require(future.get() == 42, "thread pool task failed");
}

void test_invalid_shapes_and_parser_limits() {
    auto left_shape = inferx::Shape::create({2, 3});
    auto right_shape = inferx::Shape::create({4, 2});
    std::vector<float> left_values(6, 1.0F);
    std::vector<float> right_values(8, 1.0F);
    auto left = inferx::Tensor::from_values<float>(*left_shape, left_values);
    auto right = inferx::Tensor::from_values<float>(*right_shape, right_values);
    auto result = inferx::ops::matmul(*left, *right);
    require(!result && result.error().code == inferx::ErrorCode::invalid_shape,
            "matmul accepted incompatible dimensions");

    const auto path = std::filesystem::temp_directory_path() / "inferx-invalid-model.ifx";
    {
        std::ofstream output(path);
        output << "INFERX_MODEL 1\nname invalid\nversion 1\n"
               << "input x 2 18446744073709551615 2\noutput x\n";
    }
    inferx::ModelLoader loader;
    auto model = loader.load(path);
    std::filesystem::remove(path);
    require(!model, "overflowing model shape was accepted");
}

void test_api_key_revocation_and_rate_limit() {
    inferx::security::ApiKeyStore keys;
    auto key = keys.issue("tenant", "rotation-test");
    require(key.has_value(), "API key issue failed");
    require(keys.authenticate("tenant", key->plaintext_key), "new API key did not authenticate");
    require(keys.revoke("tenant", key->key_id).has_value(), "API key revocation failed");
    require(!keys.authenticate("tenant", key->plaintext_key), "revoked API key authenticated");

    inferx::security::RateLimiter limiter(0.01, 1.0);
    require(limiter.allow("tenant"), "first token-bucket request should pass");
    require(!limiter.allow("tenant"), "token-bucket burst limit was not enforced");
}

void test_thread_pool_parallel_tasks() {
    inferx::concurrency::ThreadPool pool(4, 16);
    std::vector<std::future<int>> futures;
    for (int value = 0; value < 8; ++value) {
        futures.push_back(pool.submit([value] { return value * value; }));
    }
    int sum = 0;
    for (auto &future : futures)
        sum += future.get();
    require(sum == 140, "parallel task result mismatch");
}

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"shape_and_tensor", test_shape_and_tensor},
        {"resource_limit", test_resource_limit},
        {"operators", test_operators},
        {"model_loader_and_executor", test_model_loader_and_executor},
        {"tenant_isolation_and_service", test_tenant_isolation_and_service},
        {"memory_arena_and_thread_pool", test_memory_arena_and_thread_pool},
        {"invalid_shapes_and_parser_limits", test_invalid_shapes_and_parser_limits},
        {"api_key_revocation_and_rate_limit", test_api_key_revocation_and_rate_limit},
        {"thread_pool_parallel_tasks", test_thread_pool_parallel_tasks}};

    std::size_t failures = 0;
    for (const auto &[name, test] : tests) {
        try {
            test();
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception &error) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - failures << '/' << tests.size() << " tests passed\n";
    return failures == 0 ? 0 : 1;
}
