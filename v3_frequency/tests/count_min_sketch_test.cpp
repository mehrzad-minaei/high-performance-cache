#include "count_min_sketch.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

using namespace cache::v3;

class CountMinSketchTest : public ::testing::Test {};

TEST_F(CountMinSketchTest, BitwiseWidthRounding) {
    // Width should round up to the next power of two
    CountMinSketch<std::string> cms(4, 100);
    EXPECT_EQ(cms.width(), 128);

    CountMinSketch<std::string> cms_exact(4, 256);
    EXPECT_EQ(cms_exact.width(), 256);
}

TEST_F(CountMinSketchTest, FrequencyEstimationAndIncrement) {
    CountMinSketch<std::string> cms(4, 1024);

    EXPECT_EQ(cms.estimate("key1"), 0);

    cms.increment("key1");
    cms.increment("key1");
    cms.increment("key1");

    EXPECT_GE(cms.estimate("key1"), 3); // Frequency estimation can overestimate due to collisions, but never underestimate
    EXPECT_EQ(cms.total_additions(), 3);
}

TEST_F(CountMinSketchTest, SaturationHandling) {
    CountMinSketch<int> cms(4, 128, 100000);

    // Force count beyond uint8_t max (255)
    for (int i = 0; i < 300; ++i) {
        cms.increment(42);
    }

    // Should cap at uint8_t max
    EXPECT_EQ(cms.estimate(42), 255);
}

TEST_F(CountMinSketchTest, AgingMechanicOnSampleSize) {
    size_t sample_size = 10;
    CountMinSketch<int> cms(4, 128, sample_size);

    for (int i = 0; i < 8; ++i) {
        cms.increment(1);
    }
    EXPECT_GE(cms.estimate(1), 8);

    // Incrementing past sample_size should trigger counter halving (reset)
    cms.increment(1); // 9th
    cms.increment(1); // 10th -> Triggers reset()

    EXPECT_LE(cms.estimate(1), 5); // Half of 10
}

TEST_F(CountMinSketchTest, ClearResetsState) {
    CountMinSketch<std::string> cms;
    cms.increment("item");
    cms.increment("item");

    cms.clear();

    EXPECT_EQ(cms.estimate("item"), 0);
    EXPECT_EQ(cms.total_additions(), 0);
}