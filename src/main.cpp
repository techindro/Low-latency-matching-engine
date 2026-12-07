#include <cstdio>

#include "engine/matching_engine.hpp"

using namespace engine;

int main() {
    MatchingEngine engine;

    std::printf("sizeof(Order) = %zu bytes\n", sizeof(Order));

    // Bid 10 @ 100.50
    auto t1 = engine.submit(Order{1, Side::Buy, OrderType::Limit, 10050, 10});
    std::printf("Submitted order 1 (Buy Limit 10 @ 10050): %zu trades\n",
                t1.size());

    // Ask 6 @ 100.50 -> matches 6
    auto t2 = engine.submit(Order{2, Side::Sell, OrderType::Limit, 10050, 6});
    for (const Trade& tr : t2) {
        std::printf("Trade: buy=%llu sell=%llu price=%lld qty=%u\n",
                    static_cast<unsigned long long>(tr.buy_order_id),
                    static_cast<unsigned long long>(tr.sell_order_id),
                    static_cast<long long>(tr.price), tr.quantity);
    }

    // Cancel remaining 4 of order 1
    const bool cancelled = engine.cancel(1);
    std::printf("Cancel order 1: %s (resting orders=%zu)\n",
                cancelled ? "ok" : "not found", engine.book().order_count());

    return 0;
}
