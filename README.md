# Limit Order Book & Matching Engine (C++20)

[![CI](https://github.com/avishailuz/limit-order-book/actions/workflows/ci.yml/badge.svg)](https://github.com/avishailuz/limit-order-book/actions/workflows/ci.yml)

A high-performance **Limit Order Book (LOB)** and **Price-Time Priority (FIFO) Matching Engine** implemented in modern C++20 with CMake, unit tests, deterministic throughput benchmarks, and cross-platform GitHub Actions CI.

## Features

- **Price-Time Priority (FIFO) Matching:** Matches aggressive orders against best available resting levels using fixed-point integer tick pricing (`std::uint64_t`) to avoid floating-point rounding errors.
- **Order Types:** Supports **Limit** and **Market** orders, including partial fills and multi-level book sweeps.
- **O(1) Order Cancellation:** Uses a hash-indexed lookup table (`std::unordered_map`) storing direct iterators to both the order node (`std::list`) and its price level (`std::map`).
- **Exchange-Accurate Order Modification:**
  - Reducing quantity at the same price preserves FIFO time priority in-place.
  - Increasing quantity or changing price resets time priority and re-runs matching against the opposite side of the book.
- **Cross-Platform Build & CI:** Compiles cleanly with `/W4` (MSVC) and `-Wall -Wextra -Wpedantic` (GCC) via GitHub Actions.

## Architecture & Complexity

- **Price Levels:** `std::map<Price, std::list<Order>>` (`std::greater` for Bids, `std::less` for Asks) maintains sorted best bid / best ask levels with automatic empty-level cleanup.
- **Order Index:** `std::unordered_map<OrderId, OrderLocation>` maps each active `OrderId` directly to its list and map iterators.

| Operation | Average Complexity | Notes |
| --- | --- | --- |
| Best Bid / Best Ask | $O(1)$ | Direct access via `begin()` |
| Cancel Order | $O(1)$ | Iterator lookup + list erase (amortized) |
| Add Limit Order (resting) | $O(\log M)$ | $M$ = active price levels |
| Modify (reduce qty, same price) | $O(1)$ | In-place update; keeps FIFO priority |
| Match Order | $O(k)$ | $k$ = number of fills executed |

## Project Structure

```text
limit-order-book/
├── include/           # Public headers (types, Order, OrderBook)
├── src/               # Engine implementation & demo executable
├── tests/             # Unit test suite (8 core & edge-case tests)
├── benchmarks/        # Pre-generated 200k-op throughput benchmark
├── .github/workflows/ # Cross-platform CI (Linux & Windows)
└── CMakeLists.txt
```

## Build & Run

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run the demo or benchmark:

```bash
./build/lob_demo
./build/lob_bench
```

## Benchmark

Workload: **200,000 pre-generated mixed operations** (65% Limit, 15% Cancel, 12% Modify, 8% Market) measured in `x64-Release` mode (MSVC):

- **Elapsed Time:** 73.99 ms (69,899 trades executed, 16,106 cancels)
- **Throughput:** ~2.70M ops/sec (`2,703,130 ops/sec`)
- **Average Latency:** `369.94 ns/op`