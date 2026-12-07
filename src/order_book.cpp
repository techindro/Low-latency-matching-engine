#include "engine/order_book.hpp"

#include <algorithm>

namespace engine {

OrderBook::OrderBook(std::size_t pool_capacity) : pool_(pool_capacity) {
    order_map_.reserve(pool_capacity);
}

std::int64_t OrderBook::best_bid() const noexcept {
    return bids_.empty() ? 0 : bids_.begin()->first;
}

std::int64_t OrderBook::best_ask() const noexcept {
    return asks_.empty() ? 0 : asks_.begin()->first;
}

std::vector<Trade> OrderBook::process_order(const Order& order) {
    std::vector<Trade> trades;
    process_order(order, trades);
    return trades;
}

void OrderBook::process_order(const Order& order, std::vector<Trade>& trades) {
    if (order.type == OrderType::Cancel) {
        cancel_order(order.id);
        return;
    }

    if (order.quantity == 0) {
        return;
    }

    Order incoming = order;
    if (incoming.side == Side::Buy) {
        match_buy(incoming, trades);
    } else {
        match_sell(incoming, trades);
    }

    if (incoming.type == OrderType::Limit && incoming.quantity > 0) {
        add_resting_order(incoming);
    }
}

void OrderBook::match_buy(Order& incoming, std::vector<Trade>& trades) {
    while (incoming.quantity > 0 && !asks_.empty()) {
        auto level_it = asks_.begin();
        const std::int64_t ask_price = level_it->first;

        if (incoming.type == OrderType::Limit && incoming.price < ask_price) {
            break;
        }

        PriceLevel& level = level_it->second;
        while (incoming.quantity > 0 && !level.empty()) {
            OrderNode* resting = level.head;
            const std::uint32_t fill_qty =
                std::min(incoming.quantity, resting->order.quantity);

            trades.push_back(Trade{
                incoming.id,
                resting->order.id,
                ask_price,
                fill_qty,
            });

            incoming.quantity -= fill_qty;
            resting->order.quantity -= fill_qty;
            level.total_quantity -= fill_qty;

            if (resting->order.quantity == 0) {
                level.remove(resting);
                order_map_.erase(resting->order.id);
                pool_.deallocate(resting);
            }
        }

        if (level.empty()) {
            asks_.erase(level_it);
        }
    }
}

void OrderBook::match_sell(Order& incoming, std::vector<Trade>& trades) {
    while (incoming.quantity > 0 && !bids_.empty()) {
        auto level_it = bids_.begin();
        const std::int64_t bid_price = level_it->first;

        if (incoming.type == OrderType::Limit && incoming.price > bid_price) {
            break;
        }

        PriceLevel& level = level_it->second;
        while (incoming.quantity > 0 && !level.empty()) {
            OrderNode* resting = level.head;
            const std::uint32_t fill_qty =
                std::min(incoming.quantity, resting->order.quantity);

            trades.push_back(Trade{
                resting->order.id,
                incoming.id,
                bid_price,
                fill_qty,
            });

            incoming.quantity -= fill_qty;
            resting->order.quantity -= fill_qty;
            level.total_quantity -= fill_qty;

            if (resting->order.quantity == 0) {
                level.remove(resting);
                order_map_.erase(resting->order.id);
                pool_.deallocate(resting);
            }
        }

        if (level.empty()) {
            bids_.erase(level_it);
        }
    }
}

void OrderBook::add_resting_order(const Order& order) {
    // Ignore duplicate order IDs to keep order_map_ consistent.
    if (order_map_.find(order.id) != order_map_.end()) {
        return;
    }

    OrderNode* node = pool_.allocate();
    if (!node) {
        return;
    }

    node->order = order;
    node->prev = nullptr;
    node->next = nullptr;

    if (order.side == Side::Buy) {
        bids_[order.price].push_back(node);
    } else {
        asks_[order.price].push_back(node);
    }
    order_map_[order.id] = node;
}

bool OrderBook::cancel_order(std::uint64_t order_id) {
    auto it = order_map_.find(order_id);
    if (it == order_map_.end()) {
        return false;
    }

    OrderNode* node = it->second;
    const Side side = node->order.side;
    const std::int64_t price = node->order.price;

    if (side == Side::Buy) {
        auto level_it = bids_.find(price);
        if (level_it != bids_.end()) {
            level_it->second.remove(node);
            if (level_it->second.empty()) {
                bids_.erase(level_it);
            }
        }
    } else {
        auto level_it = asks_.find(price);
        if (level_it != asks_.end()) {
            level_it->second.remove(node);
            if (level_it->second.empty()) {
                asks_.erase(level_it);
            }
        }
    }

    order_map_.erase(it);
    pool_.deallocate(node);
    return true;
}

}  // namespace engine
