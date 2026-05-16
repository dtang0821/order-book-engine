# Performance Notes

This document captures the current benchmark methodology, observed results, and known tradeoffs for the in-memory order book engine.

## Current Architecture

The hot path is intentionally single-threaded once an order reaches the matching engine:

1. A gateway producer submits orders to a bounded SPSC ring buffer.
2. `EngineRunner` drains the ring buffer on the matching thread.
3. `MatchingEngine` routes each order into `OrderBook`.
4. `OrderBook` uses a dense price ladder indexed by integer ticks.
5. Resting orders live in a preallocated intrusive node pool.
6. Trades are emitted through callbacks to avoid per-order trade-vector allocation in the runner.
7. Event logging appends incoming orders and generated trades for audit/replay.

## Benchmark Environment

These numbers were collected locally on Windows using `g++ 14.2.0` with:

```powershell
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pedantic -Iinclude
```

Benchmarks use `std::chrono::high_resolution_clock`. They are useful for regression tracking, but they are not a substitute for hardware-counter profiling with tools such as `perf`, `cachegrind`, ETW, or platform-specific allocation tracing.

## Latest Results

### Matching Benchmark

Command:

```powershell
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pedantic -Iinclude benchmarks/MatchingBenchmark.cpp src/engine/matchingengine.cpp src/engine/orderbook.cpp src/engine/ordermatcher.cpp src/models/order.cpp src/models/orderbooklevel.cpp src/models/trade.cpp -o matching_benchmark.exe
.\matching_benchmark.exe
```

Result:

```text
Orders processed: 100000
Trades generated: 84276
Throughput: 3.88494e+06 orders/sec
p50 latency: 0.1 us
p99 latency: 0.7 us
```

### Queue Benchmark

Command:

```powershell
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -pedantic -Iinclude benchmarks/QueueBenchmark.cpp -o queue_benchmark.exe
.\queue_benchmark.exe
```

Result:

```text
Messages transferred: 1000000
Throughput: 8.27431e+07 messages/sec
```

## Optimization History

| Upgrade | Motivation | Result |
| --- | --- | --- |
| Dense price ladder | Replace `std::map` tree traversal with O(1) tick-indexed levels | More predictable lookup and better locality |
| SPSC ring buffer | Remove mutex/condition-variable queue from producer-consumer path | Nonblocking queue with explicit single-producer/single-consumer contract |
| Intrusive order pool | Remove `std::deque` chunk allocation from resting order storage | Resting order nodes are preallocated and recycled |
| Trade callbacks | Avoid allocating `std::vector<Trade>` in the runner hot path | Trades can be streamed directly to logger/market-data consumers |

## Current Bottlenecks And Tradeoffs

- The dense ladder is configured for a bounded price range and fixed tick size. That is fast, but less general than a tree book.
- The SPSC queue is intentionally not MPSC or MPMC. Multiple producers should aggregate through a gateway thread or use a future MPSC queue.
- The compatibility API still returns `std::vector<Trade>` for tests and simple callers. The low-allocation path is the callback API.
- Event logging flushes for correctness and replay visibility. Production-grade durability would likely batch, fsync by policy, or write to a memory-mapped journal.
- Benchmarks do not currently report cache misses, branch misses, or allocation counts.

## Profiling Plan

The next performance work should be profiler-driven:

1. Measure allocation counts in `MatchingBenchmark` and `EngineRunner`.
2. Measure cache misses around dense ladder access and order pool traversal.
3. Compare callback matching against vector-returning matching.
4. Profile event logging separately from matching, since disk behavior can dominate end-to-end latency.
5. Add benchmark variants for sparse price ranges, deep FIFO queues, high cancellation rates, and market-order sweeps.

## Future Work

- Multi-symbol sharding: one runner/book per symbol or symbol partition.
- Binary protocol: fixed-width order messages instead of string parsing.
- TCP gateway: network ingestion layer that feeds the SPSC/MPSC boundary.
- Durable replay journal: stronger crash-recovery semantics.
- Hardware-counter report: cache misses, branch misses, and allocator activity.
