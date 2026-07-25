#include "cache_shard.hpp"
#include <gtest/gtest.h>
#include <string>

using namespace cache::v3;

class CacheShardTest : public ::testing::Test {};

TEST_F(CacheShardTest, BasicPutAndGet) {
    CacheShard<std::string, int> shard(3, 4, 128);

    EXPECT_TRUE(shard.put("a", 1));
    EXPECT_EQ(shard.get("a").value_or(-1), 1);
    EXPECT_FALSE(shard.get("b").has_value());
    EXPECT_EQ(shard.size(), 1);
}

TEST_F(CacheShardTest, OverwriteExistingKey) {
    CacheShard<std::string, int> shard(3, 4, 128);

    shard.put("a", 1);
    EXPECT_TRUE(shard.put("a", 100)); // Should update value
    EXPECT_EQ(shard.get("a").value_or(-1), 100);
    EXPECT_EQ(shard.size(), 1);
}

TEST_F(CacheShardTest, TinyLFUDiscardsLowFrequencyCandidate) {
    // Capacity of 2
    CacheShard<std::string, std::string> shard(2, 4, 128);

    shard.put("freq1", "v1");
    shard.put("freq2", "v2");

    // Pump frequency for existing keys
    for (int i = 0; i < 5; ++i) {
        shard.get("freq1");
        shard.get("freq2");
    }

    // Attempt to insert brand new low-frequency candidate
    // Candidate frequency (1) < Victim frequency (~6)
    bool inserted = shard.put("infrequent", "v3");

    EXPECT_FALSE(inserted);
    EXPECT_FALSE(shard.contains("infrequent"));
    EXPECT_TRUE(shard.contains("freq1"));
    EXPECT_TRUE(shard.contains("freq2"));
}

TEST_F(CacheShardTest, TinyLFUAcceptsHighFrequencyCandidate) {
    CacheShard<std::string, std::string> shard(2, 4, 128);

    shard.put("cold_victim", "v1");
    shard.put("warm_key", "v2");

    // Pump warm_key frequency
    for (int i = 0; i < 5; ++i) {
        shard.get("warm_key");
    }

    // Cold candidate gets pumped outside the cache (or on failed puts) before succeeding
    // To simulate candidate_freq > victim_freq:
    // "cold_victim" has count 1. "warm_candidate" will get incremented in put()
    // Let's pre-increment "warm_candidate" frequency via attempted puts or get hits
    shard.put("warm_candidate", "temp_fail"); // count = 1 (fails, rejected)
    shard.put("warm_candidate", "temp_fail"); // count = 2 (now > cold_victim count of 1)

    // Second put should succeed and evict cold_victim
    EXPECT_TRUE(shard.contains("warm_candidate"));
    EXPECT_FALSE(shard.contains("cold_victim"));
    EXPECT_TRUE(shard.contains("warm_key"));
}

TEST_F(CacheShardTest, EraseAndClear) {
    CacheShard<int, int> shard(5, 4, 128);
    shard.put(1, 10);
    shard.put(2, 20);

    EXPECT_TRUE(shard.erase(1));
    EXPECT_FALSE(shard.contains(1));
    EXPECT_EQ(shard.size(), 1);

    shard.clear();
    EXPECT_EQ(shard.size(), 0);
}