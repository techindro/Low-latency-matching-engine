#include <cassert>
#include <cstdio>
#include <vector>

#include "engine/matching_engine.hpp"
#include "engine/order_book.hpp"
#include "engine/spsc_queue.hpp"

using namespace engine;

static void test_partial_fill_and_cancel() {
    OrderBook book;
    auto t1 = book.process_order(Order{1, Side::Buy, OrderType::Limit, 10050, 10});
    assert(t1.empty());
    assert(book.best_bid() == 10050);
    assert(book.order_count() == 1);

    auto t2 = book.process_order(Order{2, Side::Sell, OrderType::Limit, 10050, 6});
    assert(t2.size() == 1);
    assert(t2[0].buy_order_id == 1);
    assert(t2[0].sell_order_id == 2);
    assert(t2[0].price == 10050);
    assert(t2[0].quantity == 6);
    assert(book.order_count() == 1);

    assert(book.cancel_order(1));
    assert(book.order_count() == 0);
    assert(!book.has_bid());
    assert(!book.cancel_order(1));  // Double cancel
}

static void test_market_order_sweeps_multiple_levels() {
    OrderBook book;
    book.process_order(Order{1, Side::Sell, OrderType::Limit, 100, 5});
    book.process_order(Order{2, Side::Sell, OrderType::Limit, 101, 5});
    book.process_order(Order{3, Side::Sell, OrderType::Limit, 102, 5});

    auto trades = book.process_order(Order{4, Side::Buy, OrderType::Market, 0, 12});
    assert(trades.size() == 3);
    assert(trades[0].sell_order_id == 1 && trades[0].price == 100 && trades[0].quantity == 5);
    assert(trades[1].sell_order_id == 2 && trades[1].price == 101 && trades[1].quantity == 5);
    assert(trades[2].sell_order_id == 3 && trades[2].price == 102 && trades[2].quantity == 2);

    assert(book.order_count() == 1);
    assert(book.best_ask() == 102);
}

static void test_empty_book_and_invalid_cancels() {
    OrderBook book;
    auto t = book.process_order(Order{1, Side::Buy, OrderType::Market, 0, 10});
    assert(t.empty());
    assert(book.order_count() == 0);
    assert(!book.cancel_order(999));
}

static void test_fifo_priority_and_middle_cancel() {
    OrderBook book;
    book.process_order(Order{1, Side::Buy, OrderType::Limit, 500, 5});
    book.process_order(Order{2, Side::Buy, OrderType::Limit, 500, 5});
    book.process_order(Order{3, Side::Buy, OrderType::Limit, 500, 5});

    // Cancel middle order (id=2)
    assert(book.cancel_order(2));
    assert(book.order_count() == 2);

    // Sell 8 should match order 1 (5) then order 3 (3)
    auto trades = book.process_order(Order{4, Side::Sell, OrderType::Limit, 500, 8});
    assert(trades.size() == 2);
    assert(trades[0].buy_order_id == 1 && trades[0].quantity == 5);
    assert(trades[1].buy_order_id == 3 && trades[1].quantity == 3);
    assert(book.order_count() == 1);
}

static void test_spsc_queue() {
    SPSCQueue<int, 4> q;  // Usable capacity = 3
    assert(q.empty());
    assert(q.push(10));
    assert(q.push(20));
    assert(q.push(30));
    assert(!q.push(40));  // Full

    int v = 0;
    assert(q.pop(v) && v == 10);
    assert(q.pop(v) && v == 20);
    assert(q.pop(v) && v == 30);
    assert(!q.pop(v));
    assert(q.empty());
}

int main() {
    test_partial_fill_and_cancel();
    test_market_order_sweeps_multiple_levels();
    test_empty_book_and_invalid_cancels();
    test_fifo_priority_and_middle_cancel();
    test_spsc_queue();
    std::printf("All unit tests passed!\n");
    return 0;
}
