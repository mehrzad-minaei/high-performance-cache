# High-Performance Concurrent C++20 Cache

A concurrent C++20 cache evaluation suite comparing performance across three cache architectures under thread contention: single-mutex baseline LRU, lock-striped sharded LRU, and frequency-aware sharded TinyLFU using a Count-Min Sketch.

## Key Features

* **v1_baseline (Global Mutex LRU):** Thread-safe LRU cache utilizing `std::unordered_map` and a doubly linked list protected by a single `std::mutex`. Serves as the control group.
* **v2_sharded (Lock-Striped LRU):** Partitions key space across independent shards via bitwise hash routing, reducing thread contention by isolating mutexes.
* **v3_frequency (Sharded TinyLFU):** Combines lock-striped sharding with a probabilistic Count-Min Sketch to track access history, replacing pure recency eviction to prevent cache pollution without incurring global lock bottlenecks.

## Performance Analysis

Workloads are generated using a Zipfian distribution (80/20 data access pattern) under concurrent multi-threaded read/write workloads.

### Comparative Results (8 Threads / 8 Physical Cores)

| Implementation | Architecture | Throughput (Ops/sec) | Avg Latency | Hit Rate (%) |
| :--- | :--- | :--- | :--- | :--- |
| **v1_baseline** | Global Mutex LRU | 6.91 M/s | 145.0 ns | 34.8% |
| **v2_sharded** | Lock-Striped LRU | 16.74 M/s | 59.7 ns | 34.8% |
| **v3_frequency** | Sharded TinyLFU (Count-Min Sketch) | **34.39 M/s** | **29.1 ns** | **46.8%** |

### Takeaways

1. **Lock Contention:** Sharding the key space across independent locks (`v2` and `v3`) significantly reduces mutex contention across physical cores. At 8 threads, `v3_frequency` achieves a **5x throughput gain** (34.39 M/s vs 6.91 M/s) over global locking while dropping average latency down to 29.1 ns.
2. **Hit Rate Optimization:** Frequency-aware admission via TinyLFU (`v3`) increases cache hit rate from ~34.8% to **46.8%** under skewed workloads, preventing cold/one-off items from polluting the cache.

## System Specifications

* **CPU:** AMD Ryzen 7 7700X @ 4.50GHz
* **Cores/Threads:** 8 Cores / 16 Threads
* **Compiler:** GCC 15.2.0 (MSYS2, `-O3` / C++20 Release)
