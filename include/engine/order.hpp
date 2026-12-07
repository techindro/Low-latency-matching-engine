#pragma once

#include <cstdint>

namespace engine {

enum class Side : std::uint8_t { Buy = 0, Sell = 1 };

enum class OrderType : std::uint8_t { Limit = 0, Market = 1, Cancel = 2 };

// Price is an integer tick count (e.g. 10050 == 100.50), never float/double.
struct Order {
    std::uint64_t id;
    Side          side;
    OrderType     type;
    std::int64_t  price;
    std::uint32_t quantity;
};

static_assert(sizeof(Order) <= 64, "Order must fit in a single cache line");

struct Trade {
    std::uint64_t buy_order_id;
    std::uint64_t sell_order_id;
    std::int64_t  price;
    std::uint32_t quantity;
};

}  // namespace engine
