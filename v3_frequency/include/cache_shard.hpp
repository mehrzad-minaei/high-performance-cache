#pragma once

#include "count_min_sketch.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace cache::v3 {

/**
 * @brief Internal Cache Shard managing its own lock, hash map, LRU list, and Count-Min Sketch.
 */
template <typename Key, typename Value, typename Hash = std::hash<Key>>
class CacheShard {
public:
    using ListIt = typename std::list<Key>::iterator;

    CacheShard(size_t capacity, size_t sketch_depth, size_t sketch_width)
        : capacity_(capacity), sketch_(sketch_depth, sketch_width) {}

    CacheShard(const CacheShard&) = delete;
    CacheShard& operator=(const CacheShard&) = delete;

    CacheShard(CacheShard&&) noexcept = delete;
    CacheShard& operator=(CacheShard&&) noexcept = delete;

    ~CacheShard() = default;

    /**
     * @brief Retrieves a value for a key.
     * Increments frequency counter ONLY on a cache hit.
     */
    std::optional<Value> get(const Key& key) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = map_.find(key);
        if (it == map_.end()) {
            return std::nullopt;
        }

        // Cache Hit: increment frequency history & promote in LRU
        sketch_.increment(key);
        lru_list_.splice(lru_list_.begin(), lru_list_, it->second.list_it);
        
        return it->second.value;
    }

    /**
     * @brief Inserts or updates a key using TinyLFU eviction filter when full.
     */
    bool put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Record access/insertion frequency in sketch
        sketch_.increment(key);

        auto it = map_.find(key);

        // Case 1: Key already exists -> Update value & move to MRU
        if (it != map_.end()) {
            it->second.value = value;
            lru_list_.splice(lru_list_.begin(), lru_list_, it->second.list_it);
            return true;
        }

        // Case 2: Cache has capacity -> Direct insertion
        if (map_.size() < capacity_) {
            lru_list_.push_front(key);
            map_.emplace(key, Node{value, lru_list_.begin()});
            return true;
        }

        // Case 3: Cache is full -> Evaluate candidate vs LRU tail victim
        const Key& victim_key = lru_list_.back();
        uint8_t candidate_freq = sketch_.estimate(key);
        uint8_t victim_freq = sketch_.estimate(victim_key);

        if (candidate_freq > victim_freq) {
            map_.erase(victim_key);
            lru_list_.pop_back();

            lru_list_.push_front(key);
            map_.emplace(key, Node{value, lru_list_.begin()});
            return true;
        }

        return false;
    }

    bool contains(const Key& key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return map_.find(key) != map_.end();
    }

    bool erase(const Key& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = map_.find(key);
        if (it == map_.end()) {
            return false;
        }

        lru_list_.erase(it->second.list_it);
        map_.erase(it);
        return true;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        map_.clear();
        lru_list_.clear();
        sketch_.clear();
    }

    [[nodiscard]] size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return map_.size();
    }

    [[nodiscard]] size_t capacity() const noexcept {
        return capacity_;
    }

private:
    struct Node {
        Value value;
        ListIt list_it;
    };

    size_t capacity_;
    mutable std::mutex mutex_;
    std::unordered_map<Key, Node, Hash> map_;
    std::list<Key> lru_list_;
    CountMinSketch<Key, Hash> sketch_;
};

} // namespace cache::v3