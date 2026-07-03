#include "inferx/tensor/memory_arena.hpp"

#include "inferx/core/checked_math.hpp"

#include <algorithm>
#include <new>

namespace inferx {

void MemoryArena::Deleter::operator()(std::byte *pointer) const noexcept {
    if (pointer != nullptr)
        ::operator delete(pointer, std::align_val_t{alignment});
}

Result<MemoryArena> MemoryArena::create(std::size_t capacity, std::size_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return fail(ErrorCode::invalid_argument, "arena alignment must be a power of two");
    }
    MemoryArena arena;
    arena.capacity_ = capacity;
    try {
        arena.memory_ = decltype(arena.memory_){
            capacity == 0 ? nullptr
                          : static_cast<std::byte *>(::operator new(capacity, std::align_val_t{alignment})),
            Deleter{alignment}};
    } catch (const std::bad_alloc &) {
        return fail(ErrorCode::resource_limit, "memory arena allocation failed");
    }
    return arena;
}

Result<std::span<std::byte>> MemoryArena::allocate(std::size_t bytes, std::size_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return fail(ErrorCode::invalid_argument, "allocation alignment must be a power of two");
    }
    const std::size_t aligned = (offset_ + alignment - 1) & ~(alignment - 1);
    auto end = checked_add(aligned, bytes);
    if (!end)
        return std::unexpected(end.error());
    if (*end > capacity_)
        return fail(ErrorCode::resource_limit, "memory arena capacity exceeded");
    auto result = std::span<std::byte>{memory_.get() + aligned, bytes};
    offset_ = *end;
    peak_ = std::max(peak_, offset_);
    return result;
}

} // namespace inferx
