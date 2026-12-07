#pragma once

#include <atomic>
#include <cstddef>
#include <vector>

namespace engine {

// Bounded lock-free Single-Producer Single-Consumer (SPSC) ring buffer.
// Capacity must be a power of two.
template <typename T, std::size_t Capacity = 65536>
class SPSCQueue {
    static_assert((Capacity & (Capacity - 1)) == 0,
                  "SPSCQueue Capacity must be a power of two");
    static_assert(Capacity >= 2, "SPSCQueue Capacity must be at least 2");

public:
    SPSCQueue() : buffer_(Capacity), head_(0), tail_(0) {}

    SPSCQueue(const SPSCQueue&) = delete;
    SPSCQueue& operator=(const SPSCQueue&) = delete;

    bool push(const T& item) noexcept {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t next_tail = (tail + 1) & kMask;
        if (next_tail == head_.load(std::memory_order_acquire)) {
            return false;  // Queue is full
        }
        buffer_[tail] = item;
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& item) noexcept {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) {
            return false;  // Queue is empty
        }
        item = buffer_[head];
        head_.store((head + 1) & kMask, std::memory_order_release);
        return true;
    }

    bool empty() const noexcept {
        return head_.load(std::memory_order_acquire) ==
               tail_.load(std::memory_order_acquire);
    }

    std::size_t capacity() const noexcept { return Capacity - 1; }

private:
    static constexpr std::size_t kMask = Capacity - 1;

    std::vector<T> buffer_;

    alignas(64) std::atomic<std::size_t> head_;
    alignas(64) std::atomic<std::size_t> tail_;
};

}  // namespace engine
