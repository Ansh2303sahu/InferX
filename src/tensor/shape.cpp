#include "inferx/tensor/shape.hpp"

#include <sstream>

namespace inferx {

Result<Shape> Shape::create(std::vector<std::size_t> dimensions, const ResourceLimits &limits) {
    if (dimensions.size() > limits.max_rank) {
        return fail(ErrorCode::resource_limit, "tensor rank exceeds configured limit");
    }

    Shape shape;
    shape.dimensions_ = std::move(dimensions);
    shape.strides_.resize(shape.dimensions_.size(), 1);

    std::size_t count = 1;
    if (shape.dimensions_.empty()) {
        count = 1;
    } else {
        for (std::size_t index = shape.dimensions_.size(); index-- > 0;) {
            if (shape.dimensions_[index] == 0) {
                count = 0;
            } else if (count != 0) {
                auto next = checked_multiply(count, shape.dimensions_[index]);
                if (!next)
                    return std::unexpected(next.error());
                count = *next;
            }
            shape.strides_[index] = (index + 1 < shape.dimensions_.size())
                                        ? shape.strides_[index + 1] * shape.dimensions_[index + 1]
                                        : 1;
        }
    }

    shape.element_count_ = count;
    return shape;
}

std::string Shape::to_string() const {
    std::ostringstream output;
    output << '[';
    for (std::size_t i = 0; i < dimensions_.size(); ++i) {
        if (i != 0)
            output << ',';
        output << dimensions_[i];
    }
    output << ']';
    return output.str();
}

} // namespace inferx
