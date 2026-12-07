#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

#include "engine/object_pool.hpp"
#include "engine/order.hpp"

namespace engine {

struct OrderNode {
    Order      order{};
    OrderNode* prev{nullptr};
    OrderNode* next{nullptr};
};

struct PriceLevel {
    OrderNode*    head{nullptr};
    OrderNode*    tail{nullptr};
    std::uint64_t total_quantity{0};
    std::size_t   order_count{0};

    void push_back(OrderNode* node) noexcept {
        node->prev = tail;
        node->next = nullptr;
        if (tail) {
            tail->next = node;
        } else {
            head = node;
        }
        tail = node;
        total_quantity += node->order.quantity;
        ++order_count;
    }

    void remove(OrderNode* node) noexcept {
        if (node->prev) {
            node->prev->next = node->next;
        } else {
            head = node->next;
        }
        if (node->next) {
            node->next->prev = node->prev;
        } else {
            tail = node->prev;
        }
        node->prev = nullptr;
        node->next = nullptr;
        total_quantity -= node->order.quantity;
        --order_count;
    }

    bool empty() const noexcept { return order_count == 0; }
};

class OrderBook {
public:
    explicit OrderBook(std::size_t pool_capacity = 65536);

    // Process an incoming Limit, Market, or Cancel order and append any
    // resulting trades to `trades`.
    void process_order(const Order& order, std::vector<Trade>& trades);

    // Convenience overload returning trades by value.
    std::vector<Trade> process_order(const Order& order);

    // Cancel a resting order by ID in O(1) average time.
    bool cancel_order(std::uint64_t order_id);

    bool          has_bid() const noexcept { return !bids_.empty(); }
    bool          has_ask() const noexcept { return !asks_.empty(); }
    std::int64_t  best_bid() const noexcept;
    std::int64_t  best_ask() const noexcept;
    std::size_t   order_count() const noexcept { return order_map_.size(); }
    std::size_t   bid_level_count() const noexcept { return bids_.size(); }
    std::size_t   ask_level_count() const noexcept { return asks_.size(); }

private:
    void match_buy(Order& incoming, std::vector<Trade>& trades);
    void match_sell(Order& incoming, std::vector<Trade>& trades);
    void add_resting_order(const Order& order);

    std::map<std::int64_t, PriceLevel, std::greater<std::int64_t>> bids_;
    std::map<std::int64_t, PriceLevel, std::less<std::int64_t>>    asks_;
    std::unordered_map<std::uint64_t, OrderNode*>                  order_map_;
    ObjectPool<OrderNode>                                          pool_;
};

}  // namespace engine
