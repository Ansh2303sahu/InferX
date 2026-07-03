#include "inferx/model/model_loader.hpp"
#include "inferx/operators/operator_type.hpp"

#include <iostream>

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Usage: inferx-model-inspector <model.ifx>\n";
        return 2;
    }
    inferx::ModelLoader loader;
    auto model = loader.load(argv[1]);
    if (!model) {
        std::cerr << "Load failed: " << model.error().message << '\n';
        return 1;
    }
    std::cout << "Model: " << (*model)->name << '\n'
              << "Version: " << (*model)->version << '\n'
              << "SHA-256: " << (*model)->source_digest << '\n'
              << "Nodes: " << (*model)->graph->nodes().size() << '\n'
              << "Inputs: " << (*model)->graph->input_count() << '\n';
    for (const auto &node : (*model)->graph->nodes()) {
        std::cout << "- " << node.name << " [";
        if (node.kind == inferx::NodeKind::input)
            std::cout << "input";
        else if (node.kind == inferx::NodeKind::constant)
            std::cout << "constant";
        else
            std::cout << inferx::to_string(node.operation);
        std::cout << "]\n";
    }
    return 0;
}
