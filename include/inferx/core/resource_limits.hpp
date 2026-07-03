#pragma once

#include <cstddef>

namespace inferx {

struct ResourceLimits {
    std::size_t max_tensor_bytes{64U * 1024U * 1024U};
    std::size_t max_model_bytes{16U * 1024U * 1024U};
    std::size_t max_rank{8};
    std::size_t max_nodes{4096};
    std::size_t max_constants{2048};
    std::size_t max_line_length{1U * 1024U * 1024U};
};

} // namespace inferx
