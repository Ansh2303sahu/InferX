#include "inferx/operators/kernels.hpp"

#include <chrono>
#include <iostream>
#include <vector>

int main(int argc, char **argv) {
    const std::size_t size = argc > 1 ? static_cast<std::size_t>(std::stoul(argv[1])) : 256;
    auto shape = inferx::Shape::create({size, size});
    if (!shape)
        return 1;
    std::vector<float> values(size * size, 0.01F);
    auto left = inferx::Tensor::from_values<float>(*shape, values);
    auto right = inferx::Tensor::from_values<float>(*shape, values);
    if (!left || !right)
        return 1;

    const auto start = std::chrono::steady_clock::now();
    auto output = inferx::ops::matmul(*left, *right, {.max_tensor_bytes = 512U * 1024U * 1024U});
    const auto elapsed = std::chrono::steady_clock::now() - start;
    if (!output) {
        std::cerr << output.error().message << '\n';
        return 1;
    }
    const double seconds = std::chrono::duration<double>(elapsed).count();
    const double operations =
        2.0 * static_cast<double>(size) * static_cast<double>(size) * static_cast<double>(size);
    std::cout << "matrix_size=" << size << " elapsed_seconds=" << seconds
              << " gflops=" << operations / seconds / 1e9 << '\n';
    return 0;
}
