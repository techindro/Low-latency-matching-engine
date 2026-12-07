# lowlatency-matching-engine

**lowlatency-matching-engine**: a C++20 limit order book and matching engine built for predictable, low-latency order execution

It matches incoming buy and sell orders using strict **price-time priority** (best price wins first; ties break by earliest arrival time). The core idea is to avoid locks, dynamic heap allocations, and floating-point math on the hot path.

The repo is still in its early days. Right now, you'll find the core `Order` struct, a minimal demo executable, and the CMake/CI setup. The matching loop and lock-free queue are up next.

![architecture](docs/architecture.png)

## The problem

Financial exchanges and trading systems need to match thousands or millions of buy (bid) and sell (ask) orders per second while keeping tail latency (`p99` and `p99.9`) as low as possible.

A naive implementation uses mutexes around standard containers (`std::map`, `std::list`), allocates memory on every new order, and stores prices as `double`. Under heavy load, lock contention, cache misses, and allocator jitter cause latency spikes, while floating-point rounding introduces subtle comparison bugs.

Where this architecture applies:
* Electronic trading venues and exchange matching cores
* Backtesting engines and market microstructure simulators
* High-throughput event-driven order routers

## Roadmap

- [ ] Support for limit, market, and cancel orders
- [ ] Price-time priority matching engine
- [ ] Lock-free SPSC (single-producer, single-consumer) ring buffer
- [ ] Pre-allocated object pool to eliminate runtime heap allocations
- [ ] Randomized fuzz tests against a slow, brute-force reference matcher
- [ ] Throughput and latency (`p50`, `p99`, `p99.9`) benchmarks

## How it works

The engine separates order ingestion from matching across two pinned threads so the order book never needs a mutex:

1. **Ingestion:** A producer thread creates incoming orders (`Limit`, `Market`, `Cancel`) and pushes them into a bounded, lock-free SPSC ring buffer.
2. **Consumption:** A single consumer thread pops orders sequentially, eliminating race conditions on the order book.
3. **Matching:** Incoming orders walk the opposite side of the book (best ask for buys, best bid for sells), filling resting orders in FIFO order at each price level.
4. **Memory reuse:** Order nodes are pulled from and returned to a pre-allocated `ObjectPool` rather than calling `new`/`delete` mid-session.

![orderbook internals](docs/orderbook_internals.png)

## Target complexity

`P` is the number of active price levels and `N` is the number of active orders.

| Operation | Target Time | Notes |
|---|---|---|
| Add limit order | `O(log P)` or `O(1)` | `O(1)` amortized when using an indexed price array or flat map |
| Match order | `O(K)` | Proportional to `K` resting orders filled |
| Cancel order | `O(1)` | Direct lookup via order ID hash map + intrusive doubly linked list |
| Queue push / pop | `O(1)` | Wait-free / lock-free atomic index update |

## Design choices and assumptions

* **Integer prices (`int64_t`):** Prices are stored as integer ticks rather than `float` or `double` to guarantee exact comparisons and avoid rounding errors.
* **Single-threaded matching:** Only the consumer thread reads or mutates the order book, avoiding mutexes and context switches on the critical path.
* **Intrusive data structures:** Price levels use intrusive doubly linked lists so canceling an order in the middle of a queue takes `O(1)` time without shifting elements.
* **Cache locality:** Keeping order structs compact (`<= 64 bytes`) ensures each order fits cleanly within a single CPU cache line.

## Out of scope

To keep the focus strictly on core matching speed and data structure design, this project intentionally leaves out:
* Network protocols (FIX, ITCH, OUCH, or TCP/UDP sockets)
* Disk persistence, journaling, or crash recovery
* Pre-trade risk checks and margin validation

## Project layout

Here is the structure I'm building toward. Today only `order.hpp`, `main.cpp`, `CMakeLists.txt`, the CI workflow, the diagrams, and this README exist—everything else is planned.

```text
lowlatency-matching-engine/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── architecture.png         # Thread & SPSC queue data flow
│   └── orderbook_internals.png  # Price levels & O(1) cancel layout
├── include/engine/
│   ├── order.hpp                # Order, Side, OrderType (Trade struct coming soon)
│   ├── order_book.hpp           # Price levels, add/cancel logic (planned)
│   ├── matching_engine.hpp      # Core matching loop (planned)
│   ├── spsc_queue.hpp           # Lock-free ring buffer (planned)
│   └── object_pool.hpp          # Pre-allocated memory pool (planned)
├── src/
│   ├── order_book.cpp           # (planned)
│   ├── matching_engine.cpp      # (planned)
│   └── main.cpp                 # Minimal demo executable
├── tests/
│   ├── test_order_book.cpp      # Unit tests (planned)
│   └── test_random.cpp          # Differential fuzz testing (planned)
├── bench/
│   └── bench_engine.cpp         # Latency & throughput benchmarks (planned)
└── .github/workflows/ci.yml
```

## Quick start

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/engine_demo
```

## Using it in your own code *(planned API)*

```cpp
#include "engine/matching_engine.hpp"
using namespace engine;

MatchingEngine engine;
engine.submit(Order{1, Side::Buy,  OrderType::Limit,  10050, 10}); // Bid 10 @ 100.50
engine.submit(Order{2, Side::Sell, OrderType::Limit,  10050, 6});  // Ask  6 @ 100.50 -> matches 6
engine.cancel(1);                                                  // Cancels remaining 4
```

## Testing *(planned)*

* **Unit tests (`tests/test_order_book.cpp`):** Edge cases for partial fills, market orders sweeping multiple levels, empty books, and invalid cancels.
* **Differential fuzzing (`tests/test_random.cpp`):** Runs thousands of randomized order streams through both this engine and a slow, simple reference matcher to verify identical trade outputs and final book states.

## Benchmarks

Nothing measured yet. Once the matching loop and SPSC queue are wired up, I'll publish throughput (orders/sec) and tail-latency (`p50`, `p99`, `p99.9` in nanoseconds) tables here along with the CPU, OS, compiler, and build flags used.

| Workload | Orders | Throughput | p50 | p99 | p99.9 |
|---|---|---|---|---|---|
| Limit add + match | - | *TBD* | *TBD* | *TBD* | *TBD* |
| Cancel heavy | - | *TBD* | *TBD* | *TBD* | *TBD* |

## License

[MIT](LICENSE)

# lowlatency-matching-engine

**lowlatency-matching-engine**: a C++20 limit order book and matching engine built for predictable, low-latency order execution

It matches incoming buy and sell orders using strict **price-time priority** (best price wins first; ties break by earliest arrival time). The core idea is to avoid locks, dynamic heap allocations, and floating-point math on the hot path.

The repo is still in its early days. Right now, you'll find the core `Order` struct, a minimal demo executable, and the CMake/CI setup. The matching loop and lock-free queue are up next.

![architecture](docs/architecture.png)

## The problem

Financial exchanges and trading systems need to match thousands or millions of buy (bid) and sell (ask) orders per second while keeping tail latency (`p99` and `p99.9`) as low as possible.

A naive implementation uses mutexes around standard containers (`std::map`, `std::list`), allocates memory on every new order, and stores prices as `double`. Under heavy load, lock contention, cache misses, and allocator jitter cause latency spikes, while floating-point rounding introduces subtle comparison bugs.

Where this architecture applies:
* Electronic trading venues and exchange matching cores
* Backtesting engines and market microstructure simulators
* High-throughput event-driven order routers

## Roadmap

- [ ] Support for limit, market, and cancel orders
- [ ] Price-time priority matching engine
- [ ] Lock-free SPSC (single-producer, single-consumer) ring buffer
- [ ] Pre-allocated object pool to eliminate runtime heap allocations
- [ ] Randomized fuzz tests against a slow, brute-force reference matcher
- [ ] Throughput and latency (`p50`, `p99`, `p99.9`) benchmarks

## How it works

The engine separates order ingestion from matching across two pinned threads so the order book never needs a mutex:

1. **Ingestion:** A producer thread creates incoming orders (`Limit`, `Market`, `Cancel`) and pushes them into a bounded, lock-free SPSC ring buffer.
2. **Consumption:** A single consumer thread pops orders sequentially, eliminating race conditions on the order book.
3. **Matching:** Incoming orders walk the opposite side of the book (best ask for buys, best bid for sells), filling resting orders in FIFO order at each price level.
4. **Memory reuse:** Order nodes are pulled from and returned to a pre-allocated `ObjectPool` rather than calling `new`/`delete` mid-session.

![orderbook internals](docs/orderbook_internals.png)

## Target complexity

`P` is the number of active price levels and `N` is the number of active orders.

| Operation | Target Time | Notes |
|---|---|---|
| Add limit order | `O(log P)` or `O(1)` | `O(1)` amortized when using an indexed price array or flat map |
| Match order | `O(K)` | Proportional to `K` resting orders filled |
| Cancel order | `O(1)` | Direct lookup via order ID hash map + intrusive doubly linked list |
| Queue push / pop | `O(1)` | Wait-free / lock-free atomic index update |

## Design choices and assumptions

* **Integer prices (`int64_t`):** Prices are stored as integer ticks rather than `float` or `double` to guarantee exact comparisons and avoid rounding errors.
* **Single-threaded matching:** Only the consumer thread reads or mutates the order book, avoiding mutexes and context switches on the critical path.
* **Intrusive data structures:** Price levels use intrusive doubly linked lists so canceling an order in the middle of a queue takes `O(1)` time without shifting elements.
* **Cache locality:** Keeping order structs compact (`<= 64 bytes`) ensures each order fits cleanly within a single CPU cache line.

## Out of scope

To keep the focus strictly on core matching speed and data structure design, this project intentionally leaves out:
* Network protocols (FIX, ITCH, OUCH, or TCP/UDP sockets)
* Disk persistence, journaling, or crash recovery
* Pre-trade risk checks and margin validation

## Project layout

Here is the structure I'm building toward. Today only `order.hpp`, `main.cpp`, `CMakeLists.txt`, the CI workflow, the diagrams, and this README exist—everything else is planned.

```text
lowlatency-matching-engine/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── architecture.png         # Thread & SPSC queue data flow
│   └── orderbook_internals.png  # Price levels & O(1) cancel layout
├── include/engine/
│   ├── order.hpp                # Order, Side, OrderType (Trade struct coming soon)
│   ├── order_book.hpp           # Price levels, add/cancel logic (planned)
│   ├── matching_engine.hpp      # Core matching loop (planned)
│   ├── spsc_queue.hpp           # Lock-free ring buffer (planned)
│   └── object_pool.hpp          # Pre-allocated memory pool (planned)
├── src/
│   ├── order_book.cpp           # (planned)
│   ├── matching_engine.cpp      # (planned)
│   └── main.cpp                 # Minimal demo executable
├── tests/
│   ├── test_order_book.cpp      # Unit tests (planned)
│   └── test_random.cpp          # Differential fuzz testing (planned)
├── bench/
│   └── bench_engine.cpp         # Latency & throughput benchmarks (planned)
└── .github/workflows/ci.yml
```

## Quick start

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/engine_demo
```

## Using it in your own code *(planned API)*

```cpp
#include "engine/matching_engine.hpp"
using namespace engine;

MatchingEngine engine;
engine.submit(Order{1, Side::Buy,  OrderType::Limit,  10050, 10}); // Bid 10 @ 100.50
engine.submit(Order{2, Side::Sell, OrderType::Limit,  10050, 6});  // Ask  6 @ 100.50 -> matches 6
engine.cancel(1);                                                  // Cancels remaining 4
```

## Testing *(planned)*

* **Unit tests (`tests/test_order_book.cpp`):** Edge cases for partial fills, market orders sweeping multiple levels, empty books, and invalid cancels.
* **Differential fuzzing (`tests/test_random.cpp`):** Runs thousands of randomized order streams through both this engine and a slow, simple reference matcher to verify identical trade outputs and final book states.

## Benchmarks

Nothing measured yet. Once the matching loop and SPSC queue are wired up, I'll publish throughput (orders/sec) and tail-latency (`p50`, `p99`, `p99.9` in nanoseconds) tables here along with the CPU, OS, compiler, and build flags used.

| Workload | Orders | Throughput | p50 | p99 | p99.9 |
|---|---|---|---|---|---|
| Limit add + match | - | *TBD* | *TBD* | *TBD* | *TBD* |
| Cancel heavy | - | *TBD* | *TBD* | *TBD* | *TBD* |

## Author

Built and maintained by **Shubham Patel** ([@techindro](https://github.com)).

## License

[MIT](LICENSE)

