#pragma once

#include "cache_shard.hpp"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace cache::v3 {

/**
 * @brief High-performance Concurrent Cache featuring Lock Striping and TinyLFU Eviction.
 */
template <typename Key, typename Value, typename Hash = std::hash<Key>>
class TinyLFUCache {
public:
    /**
     * @param total_capacity Minimum requested overall capacity across all shards.
     * @param num_shards Exact number of shards (lock stripes).
     * @param sketch_depth Count-Min Sketch depth per shard.
     * @param sketch_width Count-Min Sketch width per shard.
     */
    explicit TinyLFUCache(size_t total_capacity,
                         size_t num_shards = 16,
                         size_t sketch_depth = 4,
                         size_t sketch_width = 2048)
        : num_shards_(std::max<size_t>(1, num_shards)),
          shard_mask_(std::has_single_bit(num_shards_) ? num_shards_ - 1 : 0) {
        
        // Integer ceiling division: ceil(total_capacity / num_shards)
        size_t capacity_per_shard = std::max<size_t>(
            1, (total_capacity + num_shards_ - 1) / num_shards_
        );
        
        shards_.reserve(num_shards_);
        for (size_t i = 0; i < num_shards_; ++i) {
            shards_.push_back(
                std::make_unique<CacheShard<Key, Value, Hash>>(
                    capacity_per_shard, sketch_depth, sketch_width
                )
            );
        }
    }

    TinyLFUCache(const TinyLFUCache&) = delete;
    TinyLFUCache& operator=(const TinyLFUCache&) = delete;

    TinyLFUCache(TinyLFUCache&&) noexcept = default;
    TinyLFUCache& operator=(TinyLFUCache&&) noexcept = default;

    ~TinyLFUCache() = default;

    [[nodiscard]] std::optional<Value> get(const Key& key) {
        return get_shard(key).get(key);
    }

    bool put(const Key& key, const Value& value) {
        return get_shard(key).put(key, value);
    }

    [[nodiscard]] bool contains(const Key& key) const {
        return get_shard(key).contains(key);
    }

    bool erase(const Key& key) {
        return get_shard(key).erase(key);
    }

    void clear() {
        for (auto& shard : shards_) {
            shard->clear();
        }
    }

    [[nodiscard]] size_t size() const {
        size_t total = 0;
        for (const auto& shard : shards_) {
            total += shard->size();
        }
        return total;
    }

    [[nodiscard]] size_t capacity() const noexcept {
        size_t total = 0;
        for (const auto& shard : shards_) {
            total += shard->capacity();
        }
        return total;
    }

    [[nodiscard]] size_t num_shards() const noexcept { return num_shards_; }

private:
    /**
     * @brief Computes shard index. Uses bitwise masking if shard_mask_ is non-zero, 
     * otherwise falls back to modulo division.
     */
    [[nodiscard]] size_t get_shard_index(const Key& key) const {
        uint64_t hash_val = hasher_(key);
        hash_val ^= (hash_val >> 16); // High bit mixing

        if (shard_mask_ != 0) {
            return static_cast<size_t>(hash_val & shard_mask_);
        } else {
            return static_cast<size_t>(hash_val % num_shards_);
        }
    }

    [[nodiscard]] CacheShard<Key, Value, Hash>& get_shard(const Key& key) {
        return *shards_[get_shard_index(key)];
    }

    [[nodiscard]] const CacheShard<Key, Value, Hash>& get_shard(const Key& key) const {
        return *shards_[get_shard_index(key)];
    }

    size_t num_shards_;
    size_t shard_mask_;
    Hash hasher_;
    std::vector<std::unique_ptr<CacheShard<Key, Value, Hash>>> shards_;
};

} // namespace cache::v3