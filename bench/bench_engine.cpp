#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

#include "engine/order_book.hpp"

using namespace engine;

static double percentile(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    const std::size_t idx =
        static_cast<std::size_t>(p * static_cast<double>(sorted.size() - 1));
    return sorted[idx];
}

static void run_bench(const char* name, const std::vector<Order>& orders) {
    OrderBook book(orders.size() + 1024);
    std::vector<Trade> trades;
    trades.reserve(16);

    std::vector<double> latencies_ns;
    latencies_ns.reserve(orders.size());

    const auto t_start = std::chrono::steady_clock::now();
    for (const Order& o : orders) {
        trades.clear();
        const auto s = std::chrono::steady_clock::now();
        book.process_order(o, trades);
        const auto e = std::chrono::steady_clock::now();
        latencies_ns.push_back(
            static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(e - s)
                    .count()));
    }
    const auto t_end = std::chrono::steady_clock::now();

    const double total_sec =
        std::chrono::duration<double>(t_end - t_start).count();
    const double throughput =
        static_cast<double>(orders.size()) / (total_sec > 0 ? total_sec : 1e-9);

    std::sort(latencies_ns.begin(), latencies_ns.end());
    std::printf("%-20s | orders=%zu | %.0f ops/sec | p50=%.0f ns | p99=%.0f ns | p99.9=%.0f ns\n",
                name, orders.size(), throughput,
                percentile(latencies_ns, 0.50),
                percentile(latencies_ns, 0.99),
                percentile(latencies_ns, 0.999));
}

int main() {
    constexpr std::size_t kOrders = 100000;
    std::mt19937_64 rng(12345);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<std::int64_t> price_dist(9950, 10050);
    std::uniform_int_distribution<std::uint32_t> qty_dist(1, 20);

    std::vector<Order> limit_orders;
    limit_orders.reserve(kOrders);
    for (std::size_t i = 1; i <= kOrders; ++i) {
        limit_orders.push_back(Order{
            static_cast<std::uint64_t>(i),
            static_cast<Side>(side_dist(rng)),
            OrderType::Limit,
            price_dist(rng),
            qty_dist(rng),
        });
    }
    run_bench("Limit add + match", limit_orders);

    std::vector<Order> cancel_heavy;
    cancel_heavy.reserve(kOrders);
    for (std::size_t i = 1; i <= kOrders / 2; ++i) {
        cancel_heavy.push_back(Order{
            static_cast<std::uint64_t>(i),
            static_cast<Side>(side_dist(rng)),
            OrderType::Limit,
            price_dist(rng),
            qty_dist(rng),
        });
        cancel_heavy.push_back(Order{
            static_cast<std::uint64_t>(i),
            Side::Buy,
            OrderType::Cancel,
            0,
            0,
        });
    }
    run_bench("Cancel heavy", cancel_heavy);

    return 0;
}
