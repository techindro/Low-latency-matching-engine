#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>

#include "engine/order_book.hpp"

using namespace engine;

// Simple brute-force reference matcher for differential fuzzing.
class ReferenceMatcher {
public:
    std::vector<Trade> process(const Order& order) {
        std::vector<Trade> trades;
        if (order.type == OrderType::Cancel) {
            for (auto it = resting_.begin(); it != resting_.end(); ++it) {
                if (it->id == order.id) {
                    resting_.erase(it);
                    break;
                }
            }
            return trades;
        }
        if (order.quantity == 0) {
            return trades;
        }

        Order incoming = order;
        while (incoming.quantity > 0) {
            int best_idx = -1;
            for (int i = 0; i < static_cast<int>(resting_.size()); ++i) {
                const Order& r = resting_[i];
                if (r.side == incoming.side) continue;
                if (incoming.type == OrderType::Limit) {
                    if (incoming.side == Side::Buy && r.price > incoming.price) continue;
                    if (incoming.side == Side::Sell && r.price < incoming.price) continue;
                }
                if (best_idx == -1) {
                    best_idx = i;
                } else {
                    const Order& b = resting_[best_idx];
                    if (incoming.side == Side::Buy && r.price < b.price) {
                        best_idx = i;
                    } else if (incoming.side == Side::Sell && r.price > b.price) {
                        best_idx = i;
                    }
                    // Tie-breaker: earliest arrival (smaller index in resting_) wins.
                }
            }

            if (best_idx == -1) break;

            Order& resting = resting_[best_idx];
            const std::uint32_t qty = std::min(incoming.quantity, resting.quantity);
            trades.push_back(Trade{
                incoming.side == Side::Buy ? incoming.id : resting.id,
                incoming.side == Side::Sell ? incoming.id : resting.id,
                resting.price,
                qty,
            });
            incoming.quantity -= qty;
            resting.quantity -= qty;
            if (resting.quantity == 0) {
                resting_.erase(resting_.begin() + best_idx);
            }
        }

        if (incoming.type == OrderType::Limit && incoming.quantity > 0) {
            resting_.push_back(incoming);
        }
        return trades;
    }

    std::size_t order_count() const { return resting_.size(); }

private:
    std::vector<Order> resting_;
};

int main() {
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int> action_dist(0, 9);
    std::uniform_int_distribution<std::int64_t> price_dist(9900, 10100);
    std::uniform_int_distribution<std::uint32_t> qty_dist(1, 50);

    OrderBook book(65536);
    ReferenceMatcher ref;

    constexpr int kNumOrders = 5000;
    std::uint64_t next_id = 1;

    for (int i = 0; i < kNumOrders; ++i) {
        const int act = action_dist(rng);
        Order o{};
        if (act < 7) {
            o = Order{next_id++, static_cast<Side>(side_dist(rng)),
                      OrderType::Limit, price_dist(rng), qty_dist(rng)};
        } else if (act < 8) {
            o = Order{next_id++, static_cast<Side>(side_dist(rng)),
                      OrderType::Market, 0, qty_dist(rng)};
        } else {
            const std::uint64_t cancel_id =
                next_id > 1 ? (rng() % (next_id - 1)) + 1 : 1;
            o = Order{cancel_id, Side::Buy, OrderType::Cancel, 0, 0};
        }

        auto t_book = book.process_order(o);
        auto t_ref = ref.process(o);

        assert(t_book.size() == t_ref.size());
        for (std::size_t j = 0; j < t_book.size(); ++j) {
            assert(t_book[j].buy_order_id == t_ref[j].buy_order_id);
            assert(t_book[j].sell_order_id == t_ref[j].sell_order_id);
            assert(t_book[j].price == t_ref[j].price);
            assert(t_book[j].quantity == t_ref[j].quantity);
        }
        assert(book.order_count() == ref.order_count());
    }

    std::printf("Differential fuzz test passed (%d random orders)!\n", kNumOrders);
    return 0;
}
