#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace engine {

// Pre-allocated object pool to avoid runtime heap allocations on the hot path.
// Uses an intrusive free-list over a contiguous std::vector<Slot>.
template <typename T>
class ObjectPool {
public:
    explicit ObjectPool(std::size_t capacity = 65536)
        : slots_(capacity), free_head_(0), available_(capacity) {
        for (std::size_t i = 0; i < capacity; ++i) {
            slots_[i].next_free = (i + 1 < capacity) ? i + 1 : kInvalidIndex;
        }
    }

    T* allocate() noexcept {
        if (free_head_ == kInvalidIndex) {
            return nullptr;
        }
        const std::size_t idx = free_head_;
        free_head_ = slots_[idx].next_free;
        --available_;
        return &slots_[idx].value;
    }

    void deallocate(T* ptr) noexcept {
        if (!ptr) {
            return;
        }
        const std::size_t idx = static_cast<std::size_t>(
            reinterpret_cast<Slot*>(ptr) - slots_.data());
        assert(idx < slots_.size() && "Pointer does not belong to this pool");
        slots_[idx].next_free = free_head_;
        free_head_ = idx;
        ++available_;
    }

    std::size_t capacity() const noexcept { return slots_.size(); }
    std::size_t available() const noexcept { return available_; }

private:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    struct Slot {
        T           value{};
        std::size_t next_free{kInvalidIndex};
    };

    std::vector<Slot> slots_;
    std::size_t       free_head_;
    std::size_t       available_;
};

}  // namespace engine
