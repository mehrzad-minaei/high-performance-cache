#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <functional>
#include <limits>

namespace cache::v3 {

/**
 * @brief A probabilistic frequency tracking data structure using a Count-Min Sketch.
 * 
 * Provides sub-linear memory frequency estimates for arbitrary keys.
 * Includes a periodic aging (decay) mechanism to prevent historical items from permanently retaining high counts.
 */
template <typename Key, typename Hash = std::hash<Key>>
class CountMinSketch {
public:
    /**
     * @param depth Number of hash functions (rows in the sketch matrix).
     * @param width Size of each counter array (rounded up to the nearest power of 2 for fast masking).
     * @param sample_size Maximum total increments before triggering a counter halving/reset.
     */
    explicit CountMinSketch(size_t depth = 4, size_t width = 2048, size_t sample_size = 10000)
        : depth_(depth),
          width_(next_power_of_two(width)),
          width_mask_(width_ - 1),
          sample_size_(sample_size),
          table_(depth_, std::vector<uint8_t>(width_, 0)),
          total_additions_(0) {}

    /**
     * @brief Increments the estimated frequency counter for a key across all rows.
     * Triggers counter aging if total_additions reaches sample_size.
     */
    void increment(const Key& key) {
        auto [h1, h2] = hash_key(key);

        for (size_t i = 0; i < depth_; ++i) {
            size_t idx = get_bucket_index(h1, h2, i);
            if (table_[i][idx] < std::numeric_limits<uint8_t>::max()) {
                table_[i][idx]++;
            }
        }

        total_additions_++;
        if (total_additions_ >= sample_size_) {
            reset();
        }
    }

    /**
     * @brief Estimates the access frequency of a key.
     * @return Minimum counter value across all rows for the key to minimize collision overestimation.
     */
    [[nodiscard]] uint8_t estimate(const Key& key) const {
        auto [h1, h2] = hash_key(key);
        uint8_t min_count = std::numeric_limits<uint8_t>::max();

        for (size_t i = 0; i < depth_; ++i) {
            size_t idx = get_bucket_index(h1, h2, i);
            min_count = std::min(min_count, table_[i][idx]);
        }

        return min_count;
    }

    /**
     * @brief Halves all counters across the matrix to age frequency history.
     */
    void reset() {
        for (size_t i = 0; i < depth_; ++i) {
            for (size_t j = 0; j < width_; ++j) {
                table_[i][j] /= 2;
            }
        }
        total_additions_ /= 2;
    }

    /**
     * @brief Resets all counters to zero and clears total additions.
     */
    void clear() {
        for (auto& row : table_) {
            std::fill(row.begin(), row.end(), 0);
        }
        total_additions_ = 0;
    }

    [[nodiscard]] size_t depth() const noexcept { return depth_; }
    [[nodiscard]] size_t width() const noexcept { return width_; }
    [[nodiscard]] size_t total_additions() const noexcept { return total_additions_; }

private:
    /**
     * @brief Computes the smallest power of two greater than or equal to n.
     */
    static size_t next_power_of_two(size_t n) {
        if (n <= 1) return 1;
        size_t p = 1;
        while (p < n) {
            p <<= 1;
        }
        return p;
    }

    /**
     * @brief Generates two 64-bit hash values from the key using Kirsch-Mitzenmacher double hashing.
     */
    [[nodiscard]] std::pair<uint64_t, uint64_t> hash_key(const Key& key) const {
        uint64_t h1 = hasher_(key);
        uint64_t h2 = h1 ^ 0x9e3779b97f4a7c15ULL;
        return {h1, h2};
    }

    /**
     * @brief Computes the bucket index for row_idx using double hashing and bitwise masking.
     */
    [[nodiscard]] size_t get_bucket_index(uint64_t h1, uint64_t h2, size_t row_idx) const {
        return static_cast<size_t>((h1 + row_idx * h2) & width_mask_);
    }

    size_t depth_;
    size_t width_;
    size_t width_mask_;
    size_t sample_size_;
    std::vector<std::vector<uint8_t>> table_;
    size_t total_additions_;
    Hash hasher_;
};

} // namespace cache::v3