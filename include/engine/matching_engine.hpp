#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

#include "engine/order.hpp"
#include "engine/order_book.hpp"
#include "engine/spsc_queue.hpp"

namespace engine {

class MatchingEngine {
public:
    explicit MatchingEngine(std::size_t pool_capacity = 65536);
    ~MatchingEngine();

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    // Synchronous API (single-threaded / direct)
    std::vector<Trade> submit(const Order& order);
    bool               cancel(std::uint64_t order_id);

    // Asynchronous SPSC pipeline API (producer pushes, consumer thread matches)
    void start();
    void stop();
    bool enqueue(const Order& order) noexcept;
    std::size_t drain();

    const OrderBook&          book() const noexcept { return book_; }
    const std::vector<Trade>& trades() const noexcept { return async_trades_; }

private:
    void consumer_loop();

    OrderBook               book_;
    SPSCQueue<Order, 65536> queue_;
    std::vector<Trade>      async_trades_;
    std::atomic<bool>       running_{false};
#if defined(_GLIBCXX_HAS_GTHREADS) || defined(_MSC_VER) || defined(__APPLE__)
    std::thread             consumer_thread_;
#endif
};

}  // namespace engine
