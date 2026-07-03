#include "inferx/graph/executor.hpp"
#include "inferx/model/model_loader.hpp"

#include <array>
#include <iostream>

int main(int argc, char **argv) {
    const std::string path = argc > 1 ? argv[1] : "models/demo.ifx";
    inferx::ModelLoader loader;
    auto model = loader.load(path);
    if (!model) {
        std::cerr << "Model load failed: " << model.error().message << '\n';
        return 1;
    }

    auto shape = inferx::Shape::create({1, 3});
    if (!shape)
        return 1;
    const std::array<float, 3> values{1.0F, 2.0F, -1.0F};
    auto tensor = inferx::Tensor::from_values<float>(*shape, values);
    if (!tensor)
        return 1;

    inferx::GraphExecutor executor;
    auto result = executor.execute(*(*model)->graph, {{"x", std::move(*tensor)}});
    if (!result) {
        std::cerr << "Inference failed: " << result.error().message << '\n';
        return 1;
    }

    const auto output = result->at("probabilities").data<float>();
    if (!output)
        return 1;
    std::cout << "probabilities:";
    for (float value : *output)
        std::cout << ' ' << value;
    std::cout << '\n';
    return 0;
}
