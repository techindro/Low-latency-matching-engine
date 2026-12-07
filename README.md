# lowlatency-matching-engine
A C++20 limit order book and matching engine with price-time priority, a lock-free SPSC queue, and latency/throughput benchmarks.

# lowlatency-matching-engine

I'm building a limit order book and matching engine in C++20. Orders match by price first, then by arrival time.

It's early. Right now you'll find the basic `Order` type, a tiny demo and the build setup. There's no matching yet.

## What I want to build
- [ ] Limit, market and cancel orders
- [ ] Price-time priority matching
- [ ] A lock-free queue with one producer and one consumer
- [ ] Random tests that compare my engine with a slow, simple matcher
- [ ] Benchmarks for throughput and p50, p99 and p99.9 latency

## How it'll fit together
One thread creates orders and pushes them into the queue. A second thread reads them, updates the order book and records trades.

## Project layout
This is the layout I'm working towards. Today only `order.hpp`, `main.cpp`, `CMakeLists.txt`, the CI file and this README (plus the license) are written.

```text
lowlatency-matching-engine/
├── CMakeLists.txt
├── README.md
├── include/engine/
│   ├── order.hpp            # Order, Side, OrderType (Trade comes later)
│   ├── order_book.hpp       # price levels, add/cancel (planned)
│   ├── matching_engine.hpp  # matching logic (planned)
│   ├── spsc_queue.hpp       # lock-free ring buffer (planned)
│   └── object_pool.hpp      # memory reuse (planned)
├── src/
│   ├── order_book.cpp       # (planned)
│   ├── matching_engine.cpp  # (planned)
│   └── main.cpp             # demo
├── tests/
│   ├── test_order_book.cpp  # (planned)
│   └── test_random.cpp      # compare with a slow matcher (planned)
├── bench/
│   └── bench_engine.cpp     # throughput, p50/p99/p99.9 (planned)
└── .github/workflows/ci.yml
```

## Build it
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/engine_demo
```

## Choices so far
I store prices as integer ticks (`int64_t`), because floating-point rounding can break price comparisons. I plan to keep matching on a single thread so the book won't need locks.

## Benchmarks
I haven't measured anything yet. When I do, I'll list the CPU, OS, compiler and flags next to the numbers.

## Not included
There's no networking, no saving to disk and no risk checks.

## License
[MIT](LICENSE)
