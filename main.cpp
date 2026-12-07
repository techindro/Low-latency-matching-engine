#include <cstdio>

#include "engine/order.hpp"

using namespace engine;

static const char* to_str(Side s) { return s == Side::Buy ? "Buy" : "Sell"; }

static const char* to_str(OrderType t) {
    switch (t) {
        case OrderType::Limit:  return "Limit";
        case OrderType::Market: return "Market";
        case OrderType::Cancel: return "Cancel";
    }
    return "?";
}

int main() {
    const Order orders[] = {
        Order{1, Side::Buy,  OrderType::Limit, 10050, 10},
        Order{2, Side::Sell, OrderType::Limit, 10050, 6},
    };

    std::printf("sizeof(Order) = %zu bytes\n", sizeof(Order));
    for (const Order& o : orders) {
        std::printf("order %llu: %s %s qty=%u price=%lld ticks\n",
                    static_cast<unsigned long long>(o.id), to_str(o.side),
                    to_str(o.type), o.quantity,
                    static_cast<long long>(o.price));
    }
    std::printf("Matching loop and SPSC queue are not implemented yet.\n");
    return 0;
}
