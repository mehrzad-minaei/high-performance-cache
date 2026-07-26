#include <benchmark/benchmark.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <random>
#include <vector>

#include "lru_cache.hpp"
#include "sharded_lru_cache.hpp"
#include "tiny_lfu_cache.hpp"

// Benchmark parameters
constexpr size_t TOTAL_CAPACITY = 10'000;
constexpr size_t NUM_SHARDS = 16;
constexpr size_t NUM_KEYS_PER_THREAD = 50'000;
constexpr uint32_t KEY_RANGE = 200'000; 

static std::vector<uint32_t> generate_workload_keys(size_t num_keys, uint32_t range, unsigned int seed) {
    std::mt19937 gen(seed);
    std::exponential_distribution<double> dist(1.5);
    
    std::vector<uint32_t> keys;
    keys.reserve(num_keys);
    for (size_t i = 0; i < num_keys; ++i) {
        uint32_t val = static_cast<uint32_t>(dist(gen) * (range / 10.0));
        keys.push_back(val % range);
    }
    return keys;
}

template <typename CacheType>
class CacheBenchmarkFixture : public benchmark::Fixture {
public:
    inline static std::unique_ptr<CacheType> cache;
    inline static std::vector<std::vector<uint32_t>> thread_keys;
    inline static std::atomic<uint64_t> total_hits{0};
    inline static std::atomic<uint64_t> total_misses{0};
    inline static std::unique_ptr<std::once_flag> init_flag = std::make_unique<std::once_flag>();

    void SetUp(const ::benchmark::State& state) override {
        // Safe one-time initialization across threads
        std::call_once(*init_flag, [&]() {
            total_hits = 0;
            total_misses = 0;

            if constexpr (std::is_same_v<CacheType, cache::v1::LRUCache<uint32_t, uint32_t>>) {
                cache = std::make_unique<CacheType>(TOTAL_CAPACITY);
            } else if constexpr (std::is_same_v<CacheType, cache::v2::ShardedLRUCache<uint32_t, uint32_t>>) {
                cache = std::make_unique<CacheType>(TOTAL_CAPACITY, NUM_SHARDS);
            } else if constexpr (std::is_same_v<CacheType, cache::v3::TinyLFUCache<uint32_t, uint32_t>>) {
                cache = std::make_unique<CacheType>(TOTAL_CAPACITY, NUM_SHARDS);
            }

            for (uint32_t i = 0; i < TOTAL_CAPACITY / 2; ++i) {
                cache->put(i, i);
            }

            thread_keys.resize(state.threads());
            for (int t = 0; t < state.threads(); ++t) {
                thread_keys[t] = generate_workload_keys(NUM_KEYS_PER_THREAD, KEY_RANGE, 42 + t);
            }
        });
    }

    void TearDown(const ::benchmark::State& state) override {
        if (state.thread_index() == 0) {
            uint64_t hits = total_hits.load();
            uint64_t misses = total_misses.load();
            uint64_t total_ops = hits + misses;

            double hit_rate = total_ops > 0 ? (static_cast<double>(hits) / total_ops) * 100.0 : 0.0;

            const_cast<benchmark::State&>(state).counters["HitRate_%"] = benchmark::Counter(hit_rate);
            const_cast<benchmark::State&>(state).counters["Hits"] = benchmark::Counter(hits);
            const_cast<benchmark::State&>(state).counters["Misses"] = benchmark::Counter(misses);

            cache.reset();
            thread_keys.clear();
            
            // Re-allocate std::once_flag for the next thread-count run
            init_flag = std::make_unique<std::once_flag>();
        }
    }
};

using BM_LRUCache_v1    = CacheBenchmarkFixture<cache::v1::LRUCache<uint32_t, uint32_t>>;
using BM_ShardedLRU_v2  = CacheBenchmarkFixture<cache::v2::ShardedLRUCache<uint32_t, uint32_t>>;
using BM_TinyLFU_v3     = CacheBenchmarkFixture<cache::v3::TinyLFUCache<uint32_t, uint32_t>>;

// --- BENCHMARK DEFINITIONS ---

BENCHMARK_DEFINE_F(BM_LRUCache_v1, ReadWriteWorkload)(benchmark::State& state) {
    const auto& keys = thread_keys[state.thread_index()];
    size_t key_idx = 0;
    size_t keys_size = keys.size();

    uint64_t local_hits = 0;
    uint64_t local_misses = 0;

    for (auto _ : state) {
        uint32_t key = keys[key_idx % keys_size];

        if (key % 5 != 0) { 
            auto res = cache->get(key);
            if (res.has_value()) {
                ++local_hits;
            } else {
                ++local_misses;
                cache->put(key, key);
            }
        } else {
            cache->put(key, key);
        }

        ++key_idx;
    }

    total_hits += local_hits;
    total_misses += local_misses;
    state.SetItemsProcessed(state.iterations());
}

BENCHMARK_DEFINE_F(BM_ShardedLRU_v2, ReadWriteWorkload)(benchmark::State& state) {
    const auto& keys = thread_keys[state.thread_index()];
    size_t key_idx = 0;
    size_t keys_size = keys.size();

    uint64_t local_hits = 0;
    uint64_t local_misses = 0;

    for (auto _ : state) {
        uint32_t key = keys[key_idx % keys_size];

        if (key % 5 != 0) {
            auto res = cache->get(key);
            if (res.has_value()) {
                ++local_hits;
            } else {
                ++local_misses;
                cache->put(key, key);
            }
        } else {
            cache->put(key, key);
        }

        ++key_idx;
    }

    total_hits += local_hits;
    total_misses += local_misses;
    state.SetItemsProcessed(state.iterations());
}

BENCHMARK_DEFINE_F(BM_TinyLFU_v3, ReadWriteWorkload)(benchmark::State& state) {
    const auto& keys = thread_keys[state.thread_index()];
    size_t key_idx = 0;
    size_t keys_size = keys.size();

    uint64_t local_hits = 0;
    uint64_t local_misses = 0;

    for (auto _ : state) {
        uint32_t key = keys[key_idx % keys_size];

        if (key % 5 != 0) {
            auto res = cache->get(key);
            if (res.has_value()) {
                ++local_hits;
            } else {
                ++local_misses;
                cache->put(key, key);
            }
        } else {
            cache->put(key, key);
        }

        ++key_idx;
    }

    total_hits += local_hits;
    total_misses += local_misses;
    state.SetItemsProcessed(state.iterations());
}

// --- REGISTER BENCHMARKS ---

BENCHMARK_REGISTER_F(BM_LRUCache_v1, ReadWriteWorkload)
    ->ThreadRange(1, 16)
    ->UseRealTime();

BENCHMARK_REGISTER_F(BM_ShardedLRU_v2, ReadWriteWorkload)
    ->ThreadRange(1, 16)
    ->UseRealTime();

BENCHMARK_REGISTER_F(BM_TinyLFU_v3, ReadWriteWorkload)
    ->ThreadRange(1, 16)
    ->UseRealTime();

BENCHMARK_MAIN();