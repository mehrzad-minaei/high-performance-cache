#include <gtest/gtest.h>
#include <string>
#include <thread>
#include <vector>

#include "tiny_lfu_cache.hpp"

namespace cache::v3::test {

class TinyLFUCacheTest : public ::testing::Test {
protected:
    // Helper default cache configuration: 100 capacity, 4 shards
    TinyLFUCache<std::string, int> cache{100, 4};
};

// --- Construction & Capacity Tests ---

TEST_F(TinyLFUCacheTest, InitializationAndCapacity) {
    // 100 total capacity divided among 4 shards = 25 per shard
    EXPECT_EQ(cache.num_shards(), 4);
    EXPECT_EQ(cache.capacity(), 100);
    EXPECT_EQ(cache.size(), 0);
}

TEST_F(TinyLFUCacheTest, NonPowerOfTwoShards) {
    // Test modulo fallback for non-power-of-two shard count
    TinyLFUCache<int, int> non_pow2_cache(100, 3);
    EXPECT_EQ(non_pow2_cache.num_shards(), 3);
    // ceil(100 / 3) = 34 per shard -> 34 * 3 = 102 total capacity
    EXPECT_EQ(non_pow2_cache.capacity(), 102);
}

TEST_F(TinyLFUCacheTest, MinimumShardsAndCapacity) {
    // Zero shards requested should default to 1 shard
    TinyLFUCache<int, int> min_cache(0, 0);
    EXPECT_EQ(min_cache.num_shards(), 1);
    EXPECT_GE(min_cache.capacity(), 1);
}

// --- CRUD Operations ---

TEST_F(TinyLFUCacheTest, PutAndGet) {
    EXPECT_TRUE(cache.put("key1", 42));
    
    auto val = cache.get("key1");
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), 42);
}

TEST_F(TinyLFUCacheTest, GetNonExistentKey) {
    auto val = cache.get("non_existent");
    EXPECT_FALSE(val.has_value());
}

TEST_F(TinyLFUCacheTest, Contains) {
    cache.put("apple", 1);
    EXPECT_TRUE(cache.contains("apple"));
    EXPECT_FALSE(cache.contains("banana"));
}

TEST_F(TinyLFUCacheTest, UpdateExistingKey) {
    cache.put("key1", 100);
    cache.put("key1", 200);

    auto val = cache.get("key1");
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), 200);
}

TEST_F(TinyLFUCacheTest, EraseKey) {
    cache.put("key1", 42);
    EXPECT_TRUE(cache.contains("key1"));

    EXPECT_TRUE(cache.erase("key1"));
    EXPECT_FALSE(cache.contains("key1"));
    EXPECT_FALSE(cache.get("key1").has_value());

    // Erasing non-existent key should return false
    EXPECT_FALSE(cache.erase("key1"));
}

TEST_F(TinyLFUCacheTest, ClearCache) {
    cache.put("k1", 1);
    cache.put("k2", 2);
    cache.put("k3", 3);
    
    EXPECT_GT(cache.size(), 0);
    
    cache.clear();
    
    EXPECT_EQ(cache.size(), 0);
    EXPECT_FALSE(cache.contains("k1"));
    EXPECT_FALSE(cache.contains("k2"));
    EXPECT_FALSE(cache.contains("k3"));
}

// --- Semantics & Concurrency ---

TEST_F(TinyLFUCacheTest, MoveSemantics) {
    cache.put("k1", 100);

    TinyLFUCache<std::string, int> moved_cache = std::move(cache);
    
    // Check state on moved-to object
    EXPECT_TRUE(moved_cache.contains("k1"));
    auto val = moved_cache.get("k1");
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), 100);
}

TEST_F(TinyLFUCacheTest, ConcurrentAccess) {
    constexpr int num_threads = 8;
    constexpr int ops_per_thread = 500;
    
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([this, t]() {
            for (int i = 0; i < ops_per_thread; ++i) {
                std::string key = "key_" + std::to_string(t) + "_" + std::to_string(i);
                cache.put(key, i);
                cache.get(key);
                cache.contains(key);
            }
        });
    }

    for (auto& th : threads) {
        th.join();
    }

    EXPECT_GT(cache.size(), 0);
}

} // namespace cache::v3::test