#include "inferx/model/model_loader.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    if (size > 1U * 1024U * 1024U)
        return 0;
    const auto path = std::filesystem::temp_directory_path() /
                      ("inferx-fuzz-" + std::to_string(static_cast<long long>(::getpid())) + ".ifx");
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(size));
    }
    inferx::ModelLoader loader({.max_model_bytes = 1U * 1024U * 1024U, .max_line_length = 64U * 1024U});
    (void)loader.load(path);
    std::error_code error;
    std::filesystem::remove(path, error);
    return 0;
}
