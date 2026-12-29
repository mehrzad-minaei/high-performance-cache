# High-Performance Concurrent C++20 Cache

A concurrent C++20 cache evaluation suite comparing performance across three cache architectures under thread contention: single-mutex baseline LRU, lock-striped sharded LRU, and frequency-aware sharded TinyLFU using a Count-Min Sketch.

## Key Features

* **v1_baseline (Global Mutex LRU):** Thread-safe LRU cache utilizing `std::unordered_map` and a doubly linked list protected by a single `std::mutex`. Serves as the control group.
* **v2_sharded (Lock-Striped LRU):** Partitions key space across independent shards via bitwise hash routing, reducing thread contention by isolating mutexes.
* **v3_frequency (Sharded TinyLFU):** Combines lock-striped sharding with a per-shard Count-Min Sketch that tracks access frequency. When a shard is full, a new key is admitted only if it is estimated to be more popular than the least recently used entry, which prevents cache pollution.

## Performance Analysis

Workloads use a skewed key distribution (exponential) over 200,000 possible keys, with a 10,000-item cache and concurrent multi-threaded access. About 80% of operations are reads (`get`, with a `put` on a miss) and 20% are writes (`put`).

### Comparative Results (8 Threads / 8 Physical Cores)

| Implementation | Architecture | Throughput (Ops/sec) | Hit Rate (%) |
| :--- | :--- | :--- | :--- |
| **v1_baseline** | Global Mutex LRU | 6.91 M/s | 34.8% |
| **v2_sharded** | Lock-Striped LRU | 16.74 M/s | 34.8% |
| **v3_frequency** | Sharded TinyLFU (Count-Min Sketch) | **34.39 M/s** | **46.8%** |

### Takeaways

1. **Throughput:** Splitting the key space across 16 independently locked shards reduces mutex contention, taking `v2_sharded` to 2.4x the baseline at 8 threads. Adding TinyLFU admission brings `v3_frequency` to **5x** (34.39 M/s vs 6.91 M/s), likely because rejecting unpopular keys avoids the cost of evicting and inserting them.
2. **Hit Rate Optimization:** Frequency-aware admission via TinyLFU (`v3`) increases cache hit rate from ~34.8% to **46.8%** under skewed workloads, preventing cold/one-off items from polluting the cache.

## System Specifications

* **CPU:** AMD Ryzen 7 7700X @ 4.50GHz
* **Cores/Threads:** 8 Cores / 16 Threads
* **Compiler:** GCC 15.2.0 (MSYS2, `-O3` / C++20 Release)
