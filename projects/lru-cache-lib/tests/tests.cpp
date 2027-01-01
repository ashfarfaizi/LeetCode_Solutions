// Minimal self-contained test runner for lru-cache-lib.
#include "concurrent_lru_cache.hpp"
#include "lfu_cache.hpp"
#include "lru_cache.hpp"
#include "ttl_lru_cache.hpp"

#include <chrono>

#include <iostream>
#include <memory>
#include <atomic>
#include <string>
#include <thread>
#include <vector>

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED: " #cond "\n"; \
        }                                                                    \
    } while (0)

static void testBasicGetPut() {
    lru::LRUCache<int, std::string> c(2);
    CHECK(!c.get(1));
    c.put(1, "one");
    c.put(2, "two");
    CHECK(c.get(1) == std::string("one"));
    CHECK(c.get(2) == std::string("two"));
    CHECK(c.size() == 2);
}

static void testEvictsLeastRecentlyUsed() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(c.get(1) == 1);  // 2 is now least recently used
    c.put(3, 3);
    CHECK(!c.get(2));
    CHECK(c.get(1) == 1);
    CHECK(c.get(3) == 3);
    c.put(4, 4);           // evicts 1
    CHECK(!c.get(1));
    CHECK(c.get(3) == 3);
    CHECK(c.get(4) == 4);
}

static void testOverwriteRefreshes() {
    lru::LRUCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    c.put("a", 10);        // overwrite moves "a" to the front
    c.put("c", 3);         // so "b" is evicted
    CHECK(c.get("a") == 10);
    CHECK(!c.get("b"));
    CHECK(c.size() == 2);
}

static void testZeroCapacityThrows() {
    bool threw = false;
    try {
        lru::LRUCache<int, int> c(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void testPeekDoesNotRefresh() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(c.peek(1) == 1);  // 1 stays least recently used
    CHECK(c.contains(1));
    c.put(3, 3);
    CHECK(!c.contains(1));
    CHECK(!c.peek(1));
    CHECK(c.contains(2));
}

static void testEraseAndClear() {
    lru::LRUCache<int, int> c(3);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(c.erase(1));
    CHECK(!c.erase(1));
    CHECK(c.size() == 1);
    c.put(3, 3);
    c.put(4, 4);
    c.put(5, 5);           // full again only now, evicts 2
    CHECK(!c.contains(2));
    c.clear();
    CHECK(c.empty());
    c.put(6, 6);
    CHECK(c.get(6) == 6);
}

static void testStats() {
    lru::LRUCache<int, int> c(2);
    CHECK(c.stats().hitRate() == 0.0);
    c.put(1, 1);
    c.put(2, 2);
    c.get(1);              // hit
    c.get(3);              // miss
    c.peek(2);             // not counted
    c.put(3, 3);           // evicts 2
    c.put(4, 4);           // evicts 1
    CHECK(c.stats().hits == 1);
    CHECK(c.stats().misses == 1);
    CHECK(c.stats().evictions == 2);
    CHECK(c.stats().hitRate() == 0.5);
    c.resetStats();
    CHECK(c.stats().hits == 0 && c.stats().evictions == 0);
}

static void testEvictionCallback() {
    std::vector<std::pair<int, std::string>> evicted;
    lru::LRUCache<int, std::string> c(2, [&](const int& k, const std::string& v) {
        evicted.emplace_back(k, v);
    });
    c.put(1, "a");
    c.put(2, "b");
    c.get(1);
    c.put(3, "c");         // evicts 2
    c.erase(1);            // explicit erase: no callback
    c.put(4, "d");
    c.put(5, "e");         // evicts 3
    CHECK(evicted.size() == 2);
    CHECK(evicted[0] == std::make_pair(2, std::string("b")));
    CHECK(evicted[1] == std::make_pair(3, std::string("c")));

    int count = 0;
    c.setEvictionCallback([&](const int&, const std::string&) { ++count; });
    c.put(6, "f");
    CHECK(count == 1);
    CHECK(evicted.size() == 2);
}

static void testResize() {
    std::vector<int> evicted;
    lru::LRUCache<int, int> c(4, [&](const int& k, const int&) { evicted.push_back(k); });
    for (int i = 1; i <= 4; ++i) c.put(i, i * 10);
    c.get(1);              // recency: 1 4 3 2
    c.resize(2);           // evicts 2 then 3
    CHECK(c.capacity() == 2);
    CHECK(c.size() == 2);
    CHECK((evicted == std::vector<int>{2, 3}));
    CHECK(c.stats().evictions == 2);
    CHECK(c.contains(1) && c.contains(4));
    c.resize(3);           // growing keeps everything
    c.put(5, 50);
    CHECK(c.size() == 3);
    CHECK(evicted.size() == 2);
    bool threw = false;
    try {
        c.resize(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(c.capacity() == 3);
}

static void testKeysAndForEach() {
    lru::LRUCache<std::string, int> c(3);
    CHECK(c.keys().empty());
    c.put("a", 1);
    c.put("b", 2);
    c.put("c", 3);
    c.get("a");
    CHECK((c.keys() == std::vector<std::string>{"a", "c", "b"}));
    int sum = 0;
    std::string order;
    c.forEach([&](const std::string& k, const int& v) {
        order += k;
        sum += v;
    });
    CHECK(order == "acb");
    CHECK(sum == 6);
    CHECK((c.keys() == std::vector<std::string>{"a", "c", "b"}));  // unchanged
    CHECK(c.stats().hits == 1);
}

static void testTouch() {
    lru::LRUCache<int, int> c(2);
    CHECK(!c.touch(1));                     // missing key
    c.put(1, 10);
    c.put(2, 20);                           // order: 2, 1
    CHECK(c.touch(1));                      // order: 1, 2
    CHECK((c.keys() == std::vector<int>{1, 2}));
    c.put(3, 30);                           // evicts 2, not 1
    CHECK(c.contains(1) && !c.contains(2));
    CHECK(c.peek(1) == 10);                 // value untouched
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
}

static void testUpdate() {
    lru::LRUCache<std::string, std::vector<int>> c(2);
    CHECK(!c.update("a", [](std::vector<int>& v) { v.push_back(1); }));
    CHECK(!c.contains("a"));                // missing keys are not inserted
    c.put("a", {1});
    c.put("b", {2});                        // order: b, a
    CHECK(c.update("a", [](std::vector<int>& v) { v.push_back(5); }));
    CHECK((c.peek("a") == std::vector<int>{1, 5}));
    CHECK((c.keys() == std::vector<std::string>{"a", "b"}));  // a is now most recent
    c.put("c", {3});                        // evicts b, not a
    CHECK(c.contains("a") && !c.contains("b"));
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
    int calls = 0;
    c.update("c", [&](std::vector<int>& v) { ++calls; v.clear(); });
    CHECK(calls == 1 && c.peek("c")->empty());
}

static void testConcurrentCache() {
    lru::ConcurrentLRUCache<int, int> c(64);
    std::atomic<int> computed{0};
    std::atomic<int> wrong{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&, t] {
            for (int i = 0; i < 1000; ++i) {
                int key = (i * 7 + t) % 128;
                int v = c.getOrCompute(key, [&] {
                    ++computed;
                    return key * key;
                });
                if (v != key * key) ++wrong;
            }
        });
    }
    for (auto& th : threads) th.join();
    CHECK(wrong.load() == 0);
    CHECK(c.size() == 64);
    CHECK(computed.load() > 0);
    lru::Stats s = c.stats();
    CHECK(s.hits + s.misses == 4000);
    c.put(5, 25);
    CHECK(c.get(5) == 25);
}

static void testPopLeastRecent() {
    int evicted = 0;
    lru::LRUCache<int, std::string> c(3, [&](const int&, const std::string&) { ++evicted; });
    CHECK(!c.popLeastRecent());
    c.put(1, "one");
    c.put(2, "two");
    c.put(3, "three");
    c.get(1);  // order is now 1, 3, 2
    auto p = c.popLeastRecent();
    CHECK(p && p->first == 2 && p->second == "two");
    CHECK(!c.contains(2));
    CHECK(c.size() == 2);
    p = c.popLeastRecent();
    CHECK(p && p->first == 3);
    CHECK(c.keys() == std::vector<int>{1});
    CHECK(evicted == 0);
    CHECK(c.stats().evictions == 0);
    c.put(4, "four");  // index stays consistent after pops
    CHECK(c.get(4) == std::string("four"));
    CHECK(c.get(1) == std::string("one"));
}

static void testLeastAndMostRecent() {
    lru::LRUCache<int, std::string> c(3);
    CHECK(!c.leastRecent() && !c.mostRecent());
    c.put(1, "one");
    CHECK(c.leastRecent() == c.mostRecent());
    c.put(2, "two");
    c.put(3, "three");
    auto lo = c.leastRecent(), hi = c.mostRecent();
    CHECK(lo && lo->first == 1 && lo->second == "one");
    CHECK(hi && hi->first == 3);
    CHECK(c.keys() == (std::vector<int>{3, 2, 1}));  // inspecting did not reorder
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
    c.get(1);
    CHECK(c.leastRecent()->first == 2 && c.mostRecent()->first == 1);
    c.put(4, "four");                                 // evicts 2, as predicted
    CHECK(!c.contains(2) && c.leastRecent()->first == 3);
}

static void testTake() {
    int evicted = 0;
    lru::LRUCache<int, std::string> c(2, [&](const int&, const std::string&) { ++evicted; });
    CHECK(!c.take(1));
    c.put(1, "one");
    c.put(2, "two");
    auto v = c.take(1);
    CHECK(v && *v == "one");
    CHECK(!c.contains(1) && c.size() == 1);
    CHECK(!c.take(1));  // already gone
    CHECK(evicted == 0 && c.stats().evictions == 0);
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
    // Freed slot is reusable without evicting the remaining entry.
    c.put(3, "three");
    CHECK(c.contains(2) && c.contains(3) && evicted == 0);
    CHECK((c.keys() == std::vector<int>{3, 2}));
    // Works for move-only values.
    lru::LRUCache<int, std::unique_ptr<int>> m(1);
    m.put(7, std::make_unique<int>(42));
    auto p = m.take(7);
    CHECK(p && *p && **p == 42 && m.empty());
}

static void testPutIfAbsent() {
    int evicted = 0;
    lru::LRUCache<int, std::string> c(2, [&](const int&, const std::string&) { ++evicted; });
    CHECK(c.putIfAbsent(1, "one"));
    CHECK(c.putIfAbsent(2, "two"));
    CHECK(!c.putIfAbsent(1, "uno"));           // existing value is kept
    CHECK(c.peek(1) == std::string("one"));
    CHECK((c.keys() == std::vector<int>{2, 1}));  // and so is its recency
    CHECK(c.putIfAbsent(3, "three"));          // evicts 1, the least recent
    CHECK(!c.contains(1) && evicted == 1);
    CHECK((c.keys() == std::vector<int>{3, 2}));
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
}

static void testEraseIf() {
    int evicted = 0;
    lru::LRUCache<int, int> c(5, [&](const int&, const int&) { ++evicted; });
    for (int i = 1; i <= 5; ++i) c.put(i, i * 10);
    c.get(2);  // order is now 2, 5, 4, 3, 1
    CHECK(c.eraseIf([](const int& k, const int&) { return k % 2 == 1; }) == 3);
    CHECK((c.keys() == std::vector<int>{2, 4}));
    CHECK(c.size() == 2 && !c.contains(1) && !c.contains(5));
    CHECK(c.eraseIf([](const int&, const int& v) { return v > 100; }) == 0);
    CHECK(evicted == 0 && c.stats().evictions == 0);
    c.put(7, 70);  // index stays consistent
    CHECK(c.get(7) == 70 && c.get(4) == 40);
    CHECK(c.eraseIf([](const int&, const int&) { return true; }) == 3);
    CHECK(c.empty());
}

static void testGetOrPut() {
    lru::LRUCache<int, int> c(2);
    int calls = 0;
    auto square = [&](int k) { return [&calls, k] { ++calls; return k * k; }; };
    CHECK(c.getOrPut(3, square(3)) == 9);
    CHECK(c.getOrPut(3, square(3)) == 9);
    CHECK(calls == 1);
    c.getOrPut(4, square(4));
    c.getOrPut(3, square(3));  // refreshes 3, so 4 is LRU
    c.getOrPut(5, square(5));  // evicts 4
    CHECK(!c.contains(4));
    CHECK(c.contains(3) && c.contains(5));
    CHECK(calls == 3);
    c.getOrPut(5, square(5)) += 1;  // reference allows in-place update
    CHECK(c.peek(5) == 26);
    CHECK(c.stats().hits == 3);
    CHECK(c.stats().misses == 3);
    CHECK(c.stats().evictions == 1);
}

static void testConcurrentForwarding() {
    lru::ConcurrentLRUCache<int, int> c(3);
    c.put(1, 10);
    c.put(2, 20);
    c.put(3, 30);
    CHECK(c.peek(1) == 10);  // no recency change: 1 stays LRU
    CHECK(c.contains(2));
    CHECK(c.keys() == (std::vector<int>{3, 2, 1}));
    c.resize(2);             // evicts 1
    CHECK(c.capacity() == 2);
    CHECK(!c.contains(1));
    CHECK(c.stats().evictions == 1);
    c.resetStats();
    CHECK(c.stats().evictions == 0);
    CHECK(c.stats().hits == 0);
}

static void testConcurrentPutIfAbsentTouchPop() {
    lru::ConcurrentLRUCache<int, int> c(3);
    CHECK(c.putIfAbsent(1, 10));
    CHECK(!c.putIfAbsent(1, 99));            // existing value kept
    CHECK(c.peek(1) == 10);
    c.put(2, 20);
    c.put(3, 30);
    CHECK(c.touch(1));                       // 1 becomes most recent
    CHECK(!c.touch(42));
    CHECK(c.keys() == (std::vector<int>{1, 3, 2}));
    auto p = c.popLeastRecent();
    CHECK(p && p->first == 2 && p->second == 20);
    CHECK(c.size() == 2);

    // Racing getOrCompute calls with different factory results must all
    // observe the single value that ended up in the cache.
    lru::ConcurrentLRUCache<int, int> shared(8);
    std::atomic<int> next{0};
    std::vector<int> seen(8);
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&, t] {
            seen[t] = shared.getOrCompute(7, [&] { return ++next; });
        });
    }
    for (auto& th : threads) th.join();
    auto stored = shared.peek(7);
    CHECK(stored.has_value());
    bool allSame = true;
    for (int v : seen) allSame = allSame && stored && v == *stored;
    CHECK(allSame);
}

// Hand-driven clock so TTL tests are deterministic.
struct FakeClock {
    using duration = std::chrono::milliseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<FakeClock>;
    static constexpr bool is_steady = true;
    static inline time_point current{};
    static time_point now() { return current; }
    static void advance(int ms) { current += duration(ms); }
};

static void testTTLCache() {
    using namespace std::chrono_literals;
    lru::TTLLRUCache<std::string, int, std::hash<std::string>, FakeClock> c(2, 100ms);
    c.put("a", 1);
    FakeClock::advance(60);
    c.put("b", 2);
    CHECK(c.get("a") == 1);
    FakeClock::advance(50);  // a is 110ms old, b is 50ms old
    CHECK(!c.contains("a"));
    CHECK(!c.get("a"));
    CHECK(c.size() == 1);    // expired a removed by get
    CHECK(c.get("b") == 2);
    c.put("b", 20);          // overwrite restarts the clock
    FakeClock::advance(90);
    CHECK(c.get("b") == 20);
    c.put("c", 3);
    FakeClock::advance(20);  // b expired, c still fresh
    CHECK(c.size() == 2);
    CHECK(c.purgeExpired() == 1);
    CHECK(c.contains("c"));
    CHECK(c.stats().misses == 1);
    bool threw = false;
    try {
        lru::TTLLRUCache<int, int, std::hash<int>, FakeClock> bad(1, 0ms);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void testTTLTimeToLiveAndRefresh() {
    using namespace std::chrono_literals;
    lru::TTLLRUCache<std::string, int, std::hash<std::string>, FakeClock> c(2, 100ms);
    CHECK(!c.timeToLive("a"));
    CHECK(!c.refresh("a"));
    c.put("a", 1);
    FakeClock::advance(30);
    CHECK(c.timeToLive("a") == std::chrono::milliseconds(70));
    c.put("b", 2);                           // order: b, a
    FakeClock::advance(50);                  // a: 20ms left, b: 50ms left
    CHECK(c.refresh("a"));                   // a: 100ms left, order: a, b
    CHECK(c.timeToLive("a") == std::chrono::milliseconds(100));
    c.put("c", 3);                           // evicts b (least recent)
    CHECK(c.contains("a") && !c.contains("b"));
    FakeClock::advance(100);                 // everything expired
    CHECK(!c.timeToLive("a"));
    CHECK(c.size() == 2);
    CHECK(!c.refresh("a"));                  // expired entry is dropped
    CHECK(c.size() == 1);
    CHECK(c.stats().hits == 0 && c.stats().misses == 0);
}

static void testLFUCache() {
    lru::LFUCache<int, int> c(2);
    c.put(1, 10);
    c.put(2, 20);
    CHECK(c.get(1) == 10);       // freq(1)=2, freq(2)=1
    c.put(3, 30);                // evicts 2 (lowest frequency)
    CHECK(!c.get(2));
    CHECK(c.get(3) == 30);       // freq(3)=2, ties with 1
    c.put(4, 40);                // tie at freq 2: evicts 1 (least recent)
    CHECK(!c.contains(1));
    CHECK(c.contains(3) && c.contains(4));
    CHECK(c.frequency(3) == 2 && c.frequency(4) == 1 && c.frequency(99) == 0);
    c.put(4, 41);                // overwrite counts as a use
    CHECK(c.frequency(4) == 2);
    CHECK(c.get(4) == 41);
    CHECK(c.stats().hits == 3 && c.stats().misses == 1 && c.stats().evictions == 2);

    CHECK(c.erase(3));
    CHECK(!c.erase(3));
    CHECK(c.size() == 1);
    c.put(5, 50);                // room after erase: no eviction
    c.put(6, 60);                // evicts 5 (freq 1) rather than 4 (freq 3)
    CHECK(c.contains(4) && c.contains(6) && !c.contains(5));
    CHECK(c.stats().evictions == 3);
    c.clear();
    CHECK(c.empty());
    c.put(7, 70);
    CHECK(c.get(7) == 70);

    bool threw = false;
    try {
        lru::LFUCache<int, int> bad(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void testLFUPeekAndResize() {
    lru::LFUCache<int, int> c(4);
    for (int k = 1; k <= 4; ++k) c.put(k, k * 10);
    c.get(1); c.get(1); c.get(2); c.get(4);   // freq: 1->3, 2->2, 3->1, 4->2
    CHECK(c.peek(3) == 30);
    CHECK(c.frequency(3) == 1);              // peek is not a use
    CHECK(!c.peek(99));
    const auto before = c.stats();
    c.peek(1);
    CHECK(c.stats().hits == before.hits && c.stats().misses == before.misses);

    c.resize(2);                             // evicts 3 (freq 1), then 2 (older of the freq-2 tie)
    CHECK(c.size() == 2 && c.capacity() == 2);
    CHECK(c.contains(1) && c.contains(4));
    CHECK(!c.contains(2) && !c.contains(3));
    CHECK(c.stats().evictions == 2);
    c.put(5, 50);                            // full again: evicts 4 (freq 2 < 3)
    CHECK(c.contains(1) && c.contains(5) && !c.contains(4));

    c.resize(3);                             // growing evicts nothing
    c.put(6, 60);
    CHECK(c.size() == 3);

    bool threw = false;
    try {
        c.resize(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw && c.capacity() == 3);
}

static void testLFUEvictionCallback() {
    std::vector<std::pair<int, int>> evicted;
    lru::LFUCache<int, int> c(2, [&](const int& k, const int& v) { evicted.emplace_back(k, v); });
    c.put(1, 10);
    c.put(2, 20);
    c.get(1);             // 1 used twice
    c.put(3, 30);         // evicts 2 (least frequent)
    c.erase(1);           // explicit erase: no callback
    CHECK(evicted.size() == 1);
    CHECK(evicted.size() == 1 && evicted[0] == std::make_pair(2, 20));

    c.put(4, 40);
    c.get(4);
    c.resize(1);          // shrinking evicts 3 (freq 1) and reports it
    CHECK(evicted.size() == 2 && evicted[1] == std::make_pair(3, 30));
    CHECK(c.contains(4) && c.size() == 1);

    int count = 0;
    c.setEvictionCallback([&](const int&, const int&) { ++count; });
    c.put(5, 50);         // evicts 4
    CHECK(count == 1 && evicted.size() == 2);
    CHECK(c.stats().evictions == 3);
}

static void testLFUGetOrPut() {
    lru::LFUCache<std::string, int> c(2);
    int calls = 0;
    auto make = [&] { ++calls; return 7; };
    CHECK(c.getOrPut("a", make) == 7);       // miss: computed once
    CHECK(c.getOrPut("a", make) == 7);       // hit: not recomputed
    CHECK(calls == 1);
    CHECK(c.frequency("a") == 2);
    CHECK(c.stats().hits == 1 && c.stats().misses == 1);

    c.getOrPut("a", make) += 1;              // reference writes through
    CHECK(c.peek("a").value_or(0) == 8);

    c.put("b", 1);
    c.getOrPut("c", [] { return 3; });       // full: evicts b (freq 1)
    CHECK(!c.contains("b") && c.contains("a") && c.contains("c"));
    CHECK(c.frequency("c") == 1);
    CHECK(c.stats().evictions == 1);
}

static void testLFUPopLeastFrequent() {
    int callbacks = 0;
    lru::LFUCache<int, std::string> c(3, [&](const int&, const std::string&) { ++callbacks; });
    CHECK(!c.popLeastFrequent());            // empty
    c.put(1, "one");
    c.put(2, "two");
    c.put(3, "three");
    c.get(1);
    c.get(1);                                // 1: freq 3
    c.get(3);                                // 3: freq 2, 2: freq 1
    auto p = c.popLeastFrequent();
    CHECK(p && p->first == 2 && p->second == "two");
    p = c.popLeastFrequent();                // min bucket emptied: next is 3
    CHECK(p && p->first == 3 && p->second == "three");
    CHECK(c.size() == 1 && c.contains(1));
    c.put(4, "four");                        // new entries start at freq 1
    c.put(5, "five");
    p = c.popLeastFrequent();                // tie at freq 1: least recent goes
    CHECK(p && p->first == 4);
    CHECK(c.stats().evictions == 0 && callbacks == 0);
    c.put(6, "six");                         // still consistent: evicts 5, not 1
    c.put(7, "seven");
    CHECK(c.contains(1) && !c.contains(5) && callbacks == 1);
    c.popLeastFrequent();
    c.popLeastFrequent();
    c.popLeastFrequent();
    CHECK(c.empty() && !c.popLeastFrequent());
}

static void testLFUEraseIf() {
    int callbacks = 0;
    lru::LFUCache<std::string, int> c(4, [&](const std::string&, const int&) { ++callbacks; });
    c.put("user:1", 1);
    c.put("user:2", 2);
    c.put("post:1", 3);
    c.put("post:2", 4);
    c.get("user:1");
    c.get("post:2");
    c.get("post:2");                                  // post:2 freq 3, user:1 freq 2
    auto isUser = [](const std::string& k, const int&) { return k.rfind("user:", 0) == 0; };
    CHECK(c.eraseIf(isUser) == 2);
    CHECK(c.size() == 2 && !c.contains("user:1") && !c.contains("user:2"));
    CHECK(c.frequency("post:2") == 3 && c.frequency("post:1") == 1);  // counts kept
    CHECK(c.eraseIf(isUser) == 0);
    CHECK(c.stats().evictions == 0 && callbacks == 0);
    c.put("a", 5);
    c.put("b", 6);
    c.put("c", 7);                                    // full: evicts post:1 (freq 1, least recent)
    CHECK(!c.contains("post:1") && callbacks == 1);
    CHECK(c.eraseIf([](const std::string&, const int& v) { return v >= 5; }) == 3);
    auto p = c.popLeastFrequent();                    // min freq recomputed: post:2
    CHECK(p && p->first == "post:2");
    CHECK(c.empty());
}

static void testLFUTake() {
    int callbacks = 0;
    lru::LFUCache<int, std::string> c(2, [&](const int&, const std::string&) { ++callbacks; });
    c.put(1, "ten");
    c.put(2, "twenty");
    c.get(2);
    c.get(2);                                        // 2 is now freq 3, 1 is freq 1
    auto v = c.take(2);                              // value is handed back
    CHECK(v && *v == "twenty");
    CHECK(!c.contains(2) && c.size() == 1);
    CHECK(!c.take(2));
    CHECK(callbacks == 0 && c.stats().evictions == 0);
    c.put(3, "thirty");             // room again: no eviction needed
    CHECK(c.size() == 2 && callbacks == 0);
    c.put(4, "forty");             // min freq is still tracked correctly
    CHECK(callbacks == 1 && c.contains(4));
}

static void testConcurrentTakeAndEraseIf() {
    lru::ConcurrentLRUCache<int, int> c(8);
    for (int i = 0; i < 6; ++i) c.put(i, i * 10);
    CHECK(c.eraseIf([](const int& k, const int&) { return k % 2 == 1; }) == 3);
    CHECK(c.keys() == (std::vector<int>{4, 2, 0}));
    auto v = c.take(2);
    CHECK(v && *v == 20 && !c.contains(2));
    CHECK(!c.take(2));
    CHECK(c.stats().evictions == 0);

    // Many threads race to take the same key: exactly one wins.
    lru::ConcurrentLRUCache<int, int> shared(4);
    shared.put(7, 70);
    std::atomic<int> winners{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([&] { if (shared.take(7)) ++winners; });
    for (auto& th : threads) th.join();
    CHECK(winners == 1 && shared.size() == 0);
}

int main() {
    testBasicGetPut();
    testEvictsLeastRecentlyUsed();
    testOverwriteRefreshes();
    testZeroCapacityThrows();
    testPeekDoesNotRefresh();
    testEraseAndClear();
    testStats();
    testEvictionCallback();
    testResize();
    testKeysAndForEach();
    testTouch();
    testUpdate();
    testPopLeastRecent();
    testTake();
    testLeastAndMostRecent();
    testGetOrPut();
    testPutIfAbsent();
    testEraseIf();
    testConcurrentCache();
    testConcurrentForwarding();
    testConcurrentPutIfAbsentTouchPop();
    testConcurrentTakeAndEraseIf();
    testTTLCache();
    testTTLTimeToLiveAndRefresh();
    testLFUCache();
    testLFUPeekAndResize();
    testLFUEvictionCallback();
    testLFUGetOrPut();
    testLFUPopLeastFrequent();
    testLFUEraseIf();
    testLFUTake();
    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
