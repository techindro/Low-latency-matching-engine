#include "engine/matching_engine.hpp"

namespace engine {

MatchingEngine::MatchingEngine(std::size_t pool_capacity)
    : book_(pool_capacity) {}

MatchingEngine::~MatchingEngine() { stop(); }

std::vector<Trade> MatchingEngine::submit(const Order& order) {
    return book_.process_order(order);
}

bool MatchingEngine::cancel(std::uint64_t order_id) {
    return book_.cancel_order(order_id);
}

void MatchingEngine::start() {
#if defined(_GLIBCXX_HAS_GTHREADS) || defined(_MSC_VER) || defined(__APPLE__)
    if (running_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }
    consumer_thread_ = std::thread(&MatchingEngine::consumer_loop, this);
#endif
}

void MatchingEngine::stop() {
#if defined(_GLIBCXX_HAS_GTHREADS) || defined(_MSC_VER) || defined(__APPLE__)
    if (!running_.exchange(false, std::memory_order_acq_rel)) {
        return;
    }
    if (consumer_thread_.joinable()) {
        consumer_thread_.join();
    }
#endif
}

bool MatchingEngine::enqueue(const Order& order) noexcept {
    return queue_.push(order);
}

std::size_t MatchingEngine::drain() {
    std::size_t count = 0;
    Order order{};
    while (queue_.pop(order)) {
        book_.process_order(order, async_trades_);
        ++count;
    }
    return count;
}

void MatchingEngine::consumer_loop() {
#if defined(_GLIBCXX_HAS_GTHREADS) || defined(_MSC_VER) || defined(__APPLE__)
    Order order{};
    while (running_.load(std::memory_order_acquire) || !queue_.empty()) {
        if (queue_.pop(order)) {
            book_.process_order(order, async_trades_);
        } else {
            std::this_thread::yield();
        }
    }
#endif
}

}  // namespace engine
