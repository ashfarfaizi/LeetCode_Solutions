#pragma once
// Header-only, fixed-capacity LRU cache.
//
// Entries live in a std::list ordered from most to least recently used, and an
// unordered_map points from each key to its list node, so get() and put() are
// O(1) on average.

#include <cstddef>
#include <functional>
#include <list>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace lru {

// Counters describing how well the cache is doing.
struct Stats {
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;

    double hitRate() const {
        std::size_t total = hits + misses;
        return total == 0 ? 0.0 : static_cast<double>(hits) / static_cast<double>(total);
    }
};

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class LRUCache {
public:
    // Called with the key and value of each entry evicted for capacity
    // (not for erase() or clear()).
    using EvictionCallback = std::function<void(const Key&, const Value&)>;

    explicit LRUCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity_ == 0) throw std::invalid_argument("LRUCache capacity must be > 0");
    }

    LRUCache(std::size_t capacity, EvictionCallback onEvict) : LRUCache(capacity) {
        onEvict_ = std::move(onEvict);
    }

    void setEvictionCallback(EvictionCallback onEvict) { onEvict_ = std::move(onEvict); }

    // Returns the value for key and marks it most recently used.
    std::optional<Value> get(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        ++stats_.hits;
        items_.splice(items_.begin(), items_, it->second);
        return it->second->second;
    }

    // Inserts or overwrites key; evicts the least recently used entry if full.
    void put(const Key& key, Value value) {
        auto it = index_.find(key);
        if (it != index_.end()) {
            it->second->second = std::move(value);
            items_.splice(items_.begin(), items_, it->second);
            return;
        }
        if (items_.size() == capacity_) evictLeastRecent();
        items_.emplace_front(key, std::move(value));
        index_[key] = items_.begin();
    }

    // Inserts key only if it is not cached yet (evicting the least recently
    // used entry when full) and returns true. An existing entry keeps its
    // value and its recency, and false is returned. Not counted in stats.
    bool putIfAbsent(const Key& key, Value value) {
        if (index_.count(key)) return false;
        if (items_.size() == capacity_) evictLeastRecent();
        items_.emplace_front(key, std::move(value));
        index_[key] = items_.begin();
        return true;
    }

    // Returns a reference to the cached value for key, inserting make() first
    // if it is missing. Counts as a hit or a miss like get(). The reference is
    // valid until the entry is removed or evicted.
    template <typename Factory>
    Value& getOrPut(const Key& key, Factory make) {
        auto it = index_.find(key);
        if (it != index_.end()) {
            ++stats_.hits;
            items_.splice(items_.begin(), items_, it->second);
            return it->second->second;
        }
        ++stats_.misses;
        Value value = make();
        if (items_.size() == capacity_) evictLeastRecent();
        items_.emplace_front(key, std::move(value));
        index_[key] = items_.begin();
        return items_.front().second;
    }

    // Marks key as most recently used without reading it, e.g. to keep a
    // hot entry alive. Returns whether key was cached. Not counted in stats.
    bool touch(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        items_.splice(items_.begin(), items_, it->second);
        return true;
    }

    // Applies fn(Value&) to the cached value for key in place (no copy out
    // and back, unlike get() + put()) and marks it most recently used.
    // Returns whether key was cached; a missing key is not inserted. Not
    // counted in stats. fn must not modify the cache.
    template <typename Fn>
    bool update(const Key& key, Fn fn) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        fn(it->second->second);
        items_.splice(items_.begin(), items_, it->second);
        return true;
    }

    // True if key is cached; does not change recency.
    bool contains(const Key& key) const { return index_.count(key) != 0; }

    // Returns the value for key without marking it as recently used.
    std::optional<Value> peek(const Key& key) const {
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        return it->second->second;
    }

    // Pointer to the stored value, or nullptr; does not change recency or
    // stats. Invalidated when the entry is removed or evicted.
    const Value* peekPtr(const Key& key) const {
        auto it = index_.find(key);
        return it == index_.end() ? nullptr : &it->second->second;
    }

    // Removes key and hands back its value (moved out, no copy), or nullopt
    // if it was not cached. A deliberate removal like erase(): not counted
    // in stats and the eviction callback is not invoked.
    std::optional<Value> take(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        std::optional<Value> out(std::move(it->second->second));
        items_.erase(it->second);
        index_.erase(it);
        return out;
    }

    // Removes key if present; returns whether anything was removed.
    bool erase(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return false;
        items_.erase(it->second);
        index_.erase(it);
        return true;
    }

    // Removes every entry for which pred(key, value) is true and returns how
    // many were removed. Like erase(), this is not counted as an eviction and
    // does not invoke the eviction callback. Recency of the rest is unchanged.
    template <typename Pred>
    std::size_t eraseIf(Pred pred) {
        std::size_t removed = 0;
        for (auto it = items_.begin(); it != items_.end();) {
            if (pred(static_cast<const Key&>(it->first), static_cast<const Value&>(it->second))) {
                index_.erase(it->first);
                it = items_.erase(it);
                ++removed;
            } else {
                ++it;
            }
        }
        return removed;
    }

    // Changes the capacity. Shrinking below size() evicts least recently used
    // entries (counted in stats and passed to the eviction callback).
    void resize(std::size_t newCapacity) {
        if (newCapacity == 0) throw std::invalid_argument("LRUCache capacity must be > 0");
        capacity_ = newCapacity;
        while (items_.size() > capacity_) evictLeastRecent();
    }

    // The entry that would be evicted next, as a (key, value) copy, or
    // nullopt if empty. Does not change recency or stats.
    std::optional<std::pair<Key, Value>> leastRecent() const {
        if (items_.empty()) return std::nullopt;
        return items_.back();
    }

    // The most recently used entry, or nullopt if empty. Read-only, like
    // leastRecent().
    std::optional<std::pair<Key, Value>> mostRecent() const {
        if (items_.empty()) return std::nullopt;
        return items_.front();
    }

    // Removes and returns the least recently used entry, or nullopt if empty.
    // This is a deliberate removal: it is not counted as an eviction and does
    // not invoke the eviction callback.
    std::optional<std::pair<Key, Value>> popLeastRecent() {
        if (items_.empty()) return std::nullopt;
        Entry victim = std::move(items_.back());
        index_.erase(victim.first);
        items_.pop_back();
        return victim;
    }

    void clear() {
        items_.clear();
        index_.clear();
    }

    // Visits entries from most to least recently used without changing
    // recency. fn receives (const Key&, const Value&) and must not modify the
    // cache.
    template <typename Fn>
    void forEach(Fn fn) const {
        for (const Entry& e : items_) fn(e.first, e.second);
    }

    // Keys ordered from most to least recently used.
    std::vector<Key> keys() const {
        std::vector<Key> out;
        out.reserve(items_.size());
        for (const Entry& e : items_) out.push_back(e.first);
        return out;
    }

    // Hit/miss counts come from get() and getOrPut() only; peek() and contains() are not counted.
    const Stats& stats() const { return stats_; }
    void resetStats() { stats_ = Stats{}; }

    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    std::size_t capacity() const { return capacity_; }

private:
    using Entry = std::pair<Key, Value>;

    void evictLeastRecent() {
        Entry victim = std::move(items_.back());
        index_.erase(victim.first);
        items_.pop_back();
        ++stats_.evictions;
        if (onEvict_) onEvict_(victim.first, victim.second);
    }

    std::size_t capacity_;
    Stats stats_;
    EvictionCallback onEvict_;
    std::list<Entry> items_;
    std::unordered_map<Key, typename std::list<Entry>::iterator, Hash> index_;
};

}  // namespace lru
