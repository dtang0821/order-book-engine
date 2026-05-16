# Order Book Engine

A low-latency C++17 in-memory matching engine built around price-time priority, dense price ladders, pooled resting orders, and a single-threaded matching core.

The project is intentionally small and explicit. It favors readable systems code over framework weight, while still modeling the architecture used by real matching systems: gateway ingestion, queue boundary, deterministic matching thread, trade callbacks, market data, and replayable event logs.

![Architecture](docs/architecture.png)

## Features

- Limit and market orders
- Buy/sell matching with price-time priority
- Partial fills and multi-level sweeps
- Dense tick-indexed price ladder
- Preallocated intrusive order-node pool
- Order cancellation through an order-location index
- Callback-based trade emission
- Bounded SPSC ring buffer for gateway-to-engine handoff
- Single matching thread via `EngineRunner`
- Best bid / best ask market data updates
- Append-only event logging and basic replay loader
- Unit tests and microbenchmarks

## Architecture

The hot path is:

```text
gateway producer
  -> bounded SPSC ring buffer
  -> EngineRunner matching thread
  -> MatchingEngine
  -> OrderBook dense ladder
  -> trade callback / market data / event log
```

The matcher itself remains single-threaded. That keeps the order book free of locks and gives deterministic sequencing. Scaling should happen above this layer through symbol sharding, for example one runner per symbol or symbol partition.

## Build

The repository currently uses direct compiler commands rather than a build system.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/engine/enginerunner.cpp src/engine/matchingengine.cpp src/engine/orderbook.cpp src/engine/ordermatcher.cpp src/logging/eventlogger.cpp src/logging/replayengine.cpp src/models/order.cpp src/models/orderbooklevel.cpp src/models/trade.cpp -o order_engine_demo.exe
.\order_engine_demo.exe
```

## Tests

Matching tests:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/MatchingTests.cpp src/engine/matchingengine.cpp src/engine/orderbook.cpp src/engine/ordermatcher.cpp src/models/order.cpp src/models/orderbooklevel.cpp src/models/trade.cpp -o matching_tests.exe
.\matching_tests.exe
```

Runner/replay tests:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/EngineRunnerTests.cpp src/engine/enginerunner.cpp src/engine/matchingengine.cpp src/engine/orderbook.cpp src/engine/ordermatcher.cpp src/logging/eventlogger.cpp src/logging/replayengine.cpp src/models/order.cpp src/models/orderbooklevel.cpp src/models/trade.cpp -o engine_runner_tests.exe
.\engine_runner_tests.exe
```

Queue tests:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/QueueTests.cpp -o queue_tests.exe
.\queue_tests.exe
```

## Benchmarks

Matching benchmark:

```powershell
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pedantic -Iinclude benchmarks/MatchingBenchmark.cpp src/engine/matchingengine.cpp src/engine/orderbook.cpp src/engine/ordermatcher.cpp src/models/order.cpp src/models/orderbooklevel.cpp src/models/trade.cpp -o matching_benchmark.exe
.\matching_benchmark.exe
```

Latest local run:

```text
Orders processed: 100000
Trades generated: 84276
Throughput: 3.88494e+06 orders/sec
p50 latency: 0.1 us
p99 latency: 0.7 us
```

Queue benchmark:

```powershell
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pedantic -Iinclude benchmarks/QueueBenchmark.cpp -o queue_benchmark.exe
.\queue_benchmark.exe
```

Latest local run:

```text
Messages transferred: 1000000
Throughput: 8.27431e+07 messages/sec
```

More detail is in [docs/performance.md](docs/performance.md).

## Design Notes

- `OrderBook` uses a fixed tick size and bounded price ladder. This is fast and cache-friendly, but intentionally less general than a tree map.
- `LockFreeQueue` is SPSC, not MPSC or MPMC. Multiple direct producers require a different queue or a gateway aggregation layer.
- The compatibility matching API still returns `std::vector<Trade>`. The low-allocation path uses trade callbacks.
- Event logging is correctness-first and flushes writes. Production durability would need a more formal journal policy.

## Next High-ROI Work

- Multi-symbol sharding with one matching runner per symbol partition
- Binary order protocol and TCP gateway
- Hardware-counter profiling report
- CMake or another repeatable build/test harness
- More benchmark scenarios: sparse prices, heavy cancellation, deep FIFO queues, market sweeps
