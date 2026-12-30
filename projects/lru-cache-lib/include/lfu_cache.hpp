#pragma once
// Header-only, fixed-capacity LFU (least frequently used) cache.
//
// Each entry carries a use count. Entries with the same count live in one
// std::list ordered from most to least recently used, so ties are broken by
// recency (the least recently used of the least frequently used entries is
// evicted). A map from key to list node plus the current minimum count keep
// get() and put() O(1) on average.

#include "lru_cache.hpp"  // for lru::Stats

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace lru {

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class LFUCache {
public:
    // Called with the key and value of each entry evicted for capacity,
    // whether by put() or by a shrinking resize() (not for erase()/clear()).
    using EvictionCallback = std::function<void(const Key&, const Value&)>;

    explicit LFUCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity_ == 0) throw std::invalid_argument("LFUCache capacity must be > 0");
    }

    LFUCache(std::size_t capacity, EvictionCallback onEvict) : LFUCache(capacity) {
        onEvict_ = std::move(onEvict);
    }

    void setEvictionCallback(EvictionCallback onEvict) { onEvict_ = std::move(onEvict); }

    // Returns the value and bumps its use count, or nullopt on a miss.
    std::optional<Value> get(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        ++stats_.hits;
        touch(it->second);
        return it->second.node->value;
    }

    // Inserts or overwrites key. Overwriting counts as a use. Inserting into a
    // full cache first evicts the least frequently used entry.
    void put(const Key& key, Value value) {
        auto it = index_.find(key);
        if (it != index_.end()) {
            it->second.node->value = std::move(value);
            touch(it->second);
            return;
        }
        if (index_.size() == capacity_) evictOne();
        auto& bucket = buckets_[1];
        bucket.push_front(Node{key, std::move(value)});
        index_.emplace(key, Entry{1, bucket.begin()});
        minFreq_ = 1;
    }

    // Returns a reference to the cached value for key, inserting make() with
    // a use count of 1 first if it is missing (evicting if full). A hit counts
    // as a use. Counts as a hit or a miss like get(). The reference stays
    // valid until the entry is removed or evicted.
    template <typename Factory>
    Value& getOrPut(const Key& key, Factory make) {
        auto it = index_.find(key);
        if (it != index_.end()) {
            ++stats_.hits;
            touch(it->second);
            return it->second.node->value;
        }
        ++stats_.misses;
        Value value = make();
        if (index_.size() == capacity_) evictOne();
        auto& bucket = buckets_[1];
        bucket.push_front(Node{key, std::move(value)});
        index_.emplace(key, Entry{1, bucket.begin()});
        minFreq_ = 1;
        return bucket.front().value;
    }

    // Use count of key (0 if absent). Does not count as a use.
    std::size_t frequency(const Key& key) const {
        auto it = index_.find(key);
        return it == index_.end() ? 0 : it->second.freq;
    }

    bool contains(const Key& key) const { return index_.count(key) > 0; }

    // Returns the value without counting a use or touching stats.
    std::optional<Value> peek(const Key& key) const {
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        return it->second.node->value;
    }

    // Changes the capacity. Shrinking evicts least frequently used entries
    // (least recent first among ties) until the cache fits; each counts as
    // an eviction in stats().
    void resize(std::size_t newCapacity) {
        if (newCapacity == 0) throw std::invalid_argument("LFUCache capacity must be > 0");
        capacity_ = newCapacity;
        while (index_.size() > capacity_) {
            evictOne();
            recomputeMinFreq();
        }
    }

    bool erase(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        removeFromBucket(it->second);
        index_.erase(it);
        return true;
    }

    // Removes key and hands back its value (moved out, no copy), or nullopt
    // if it was not cached. Like erase(): not counted in stats and the
    // eviction callback is not invoked.
    std::optional<Value> take(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        std::optional<Value> out(std::move(it->second.node->value));
        removeFromBucket(it->second);
        index_.erase(it);
        return out;
    }

    // Removes every entry for which pred(key, value) is true and returns how
    // many were removed, e.g. to drop all keys under an invalidated prefix.
    // Like erase(), this is not counted as an eviction and does not invoke
    // the eviction callback. Use counts and recency of the rest are kept.
    template <typename Pred>
    std::size_t eraseIf(Pred pred) {
        std::size_t removed = 0;
        for (auto b = buckets_.begin(); b != buckets_.end();) {
            Bucket& bucket = b->second;
            for (auto n = bucket.begin(); n != bucket.end();) {
                if (pred(static_cast<const Key&>(n->key), static_cast<const Value&>(n->value))) {
                    index_.erase(n->key);
                    n = bucket.erase(n);
                    ++removed;
                } else {
                    ++n;
                }
            }
            b = bucket.empty() ? buckets_.erase(b) : std::next(b);
        }
        if (removed > 0) recomputeMinFreq();
        return removed;
    }

    // Removes and returns the entry put() would evict next (least frequently
    // used, least recent among ties), or nullopt if empty. Like
    // LRUCache::popLeastRecent() this is a deliberate removal: it is not
    // counted as an eviction and does not invoke the eviction callback.
    std::optional<std::pair<Key, Value>> popLeastFrequent() {
        if (index_.empty()) return std::nullopt;
        auto b = buckets_.find(minFreq_);
        Node victim = std::move(b->second.back());
        b->second.pop_back();
        index_.erase(victim.key);
        if (b->second.empty()) {
            buckets_.erase(b);
            recomputeMinFreq();
        }
        return std::make_pair(std::move(victim.key), std::move(victim.value));
    }

    void clear() {
        index_.clear();
        buckets_.clear();
        minFreq_ = 0;
    }

    std::size_t size() const { return index_.size(); }
    bool empty() const { return index_.empty(); }
    std::size_t capacity() const { return capacity_; }
    const Stats& stats() const { return stats_; }
    void resetStats() { stats_ = Stats{}; }

private:
    struct Node {
        Key key;
        Value value;
    };
    using Bucket = std::list<Node>;
    struct Entry {
        std::size_t freq;
        typename Bucket::iterator node;
    };

    // Moves the entry to the front of the next-higher frequency bucket.
    void touch(Entry& e) {
        Bucket& from = buckets_[e.freq];
        Bucket& to = buckets_[e.freq + 1];
        to.splice(to.begin(), from, e.node);
        if (from.empty()) {
            buckets_.erase(e.freq);
            if (minFreq_ == e.freq) ++minFreq_;
        }
        ++e.freq;
    }

    void removeFromBucket(const Entry& e) {
        auto b = buckets_.find(e.freq);
        b->second.erase(e.node);
        if (b->second.empty()) {
            buckets_.erase(b);
            if (minFreq_ == e.freq) recomputeMinFreq();
        }
    }

    void recomputeMinFreq() {
        minFreq_ = 0;
        for (const auto& [f, _] : buckets_)
            if (minFreq_ == 0 || f < minFreq_) minFreq_ = f;
    }

    void evictOne() {
        Bucket& b = buckets_[minFreq_];
        Node victim = std::move(b.back());
        b.pop_back();
        index_.erase(victim.key);
        if (b.empty()) buckets_.erase(minFreq_);
        ++stats_.evictions;
        // put() resets minFreq_ to 1 immediately after evicting.
        // The entry is fully removed before the callback runs.
        if (onEvict_) onEvict_(victim.key, victim.value);
    }

    std::size_t capacity_;
    std::size_t minFreq_ = 0;
    std::unordered_map<Key, Entry, Hash> index_;
    std::unordered_map<std::size_t, Bucket> buckets_;
    Stats stats_;
    EvictionCallback onEvict_;
};

}  // namespace lru
