# lru-cache-lib

A small header-only C++17 LRU (least recently used) cache.

`lru::LRUCache<Key, Value>` keeps at most `capacity` entries. Reading or
writing a key makes it the most recently used; inserting into a full cache
evicts the least recently used entry. `get` and `put` are O(1) on average
(a `std::list` for recency order plus an `std::unordered_map` index).

```cpp
#include "lru_cache.hpp"

lru::LRUCache<int, std::string> cache(2);
cache.put(1, "one");
cache.put(2, "two");
cache.get(1);            // std::optional -> "one"; 2 is now least recent
cache.put(3, "three");   // evicts 2
cache.get(2);            // std::nullopt
```

Other operations:

| call            | effect                                              |
|-----------------|-----------------------------------------------------|
| `getOrPut(k, f)` | value for `k`, inserting `f()` first if missing  |
| `putIfAbsent(k, v)` | inserts only if `k` is missing; returns whether it did, never touches an existing entry |
| `peek(k)`       | like `get` but does not change recency              |
| `contains(k)`   | membership test, does not change recency            |
| `touch(k)`      | marks `k` most recently used without reading it; returns whether it was cached |
| `update(k, fn)` | applies `fn(Value&)` to `k`'s value in place and marks it most recent; returns whether it was cached, never inserts |
| `peekPtr(k)`    | pointer to the stored value or `nullptr`, no copy   |
| `erase(k)`      | removes `k`, returns whether it was present         |
| `take(k)`       | removes `k` and returns its value (moved out), or `nullopt` |
| `eraseIf(pred)` | removes entries where `pred(k, v)` holds, returns the count |
| `popLeastRecent()` | removes and returns the LRU `(key, value)` pair  |
| `leastRecent()`, `mostRecent()` | copies of the next eviction victim / newest entry, without changing recency |
| `clear()`       | removes everything                                  |
| `resize(n)`     | changes capacity; shrinking evicts LRU entries      |
| `keys()`        | keys from most to least recently used               |
| `forEach(fn)`   | visits `(key, value)` pairs in that order           |
| `size()`, `empty()`, `capacity()` | the obvious                       |

`stats()` returns hit, miss and eviction counters plus `hitRate()`;
only `get` and `getOrPut` count towards hits and misses. `resetStats()` zeroes them.

To react to capacity evictions (for example to write dirty entries back),
pass a callback to the constructor or `setEvictionCallback`:

```cpp
lru::LRUCache<std::string, Page> pages(64, [](const std::string& key, const Page& p) {
    if (p.dirty) flush(key, p);
});
```

The callback runs after the entry has been removed and is not called for
`erase()`, `take()`, `eraseIf()`, `popLeastRecent()` or `clear()`.

For use from several threads, `lru::ConcurrentLRUCache` (in
`concurrent_lru_cache.hpp`) guards a cache with a single mutex. It offers
the same `get`, `put`, `peek`, `contains`, `erase`, `clear`, `resize`,
`keys` (a snapshot), `stats`, `resetStats`, `putIfAbsent`, `touch`,
`take`, `eraseIf` and `popLeastRecent`, and adds `getOrCompute(key, factory)`:

```cpp
lru::ConcurrentLRUCache<int, Result> results(1024);
Result r = results.getOrCompute(id, [&] { return expensiveLookup(id); });
```

The factory runs outside the lock, so it may run more than once for the same
key under contention. Only the first computed value is stored, and every
racing caller gets that stored value back.

For data that goes stale, `lru::TTLLRUCache` (in `ttl_lru_cache.hpp`) also
expires each entry a fixed time after it was written:

```cpp
lru::TTLLRUCache<std::string, Token> tokens(256, std::chrono::minutes(5));
tokens.put(user, token);
if (auto t = tokens.get(user)) use(*t);  // nullopt once 5 minutes have passed
tokens.purgeExpired();                    // optional sweep, returns count removed
```

Expired entries are removed lazily on lookup (counting as a miss) or by
`purgeExpired()`, so `size()` may include entries that have expired but not
been touched yet. The clock is the last template parameter (default
`std::chrono::steady_clock`), which lets tests substitute a fake one.

`timeToLive(k)` reports how long a live entry has left (`nullopt` if it is
missing or expired), and `refresh(k)` restarts its timer and marks it most
recently used without rewriting the value, which suits sliding sessions:

```cpp
if (sessions.refresh(sessionId)) serve(request);  // extends by the full ttl
else redirectToLogin();
```

Neither call counts towards hits or misses.

When access frequency matters more than recency, `lru::LFUCache` (in
`lfu_cache.hpp`) evicts the least frequently used entry instead, breaking
ties by recency. `get`, `put`, `contains`, `erase` and `clear` mirror
`LRUCache`, `frequency(k)` reports an entry's use count, and `stats()` /
`resetStats()` work the same way. Overwriting a key counts as a use.
`peek(k)` reads a value without counting a use, and `resize(n)` changes the
capacity, evicting the least frequently used entries when shrinking.
An eviction callback can be passed to the constructor or set later with
`setEvictionCallback`, exactly as for `LRUCache`; it fires for evictions
caused by `put` or by a shrinking `resize`, never for `erase`/`clear`.
`getOrPut(k, make)` returns a reference to the cached value, calling
`make()` only on a miss; a hit counts as a use, like `get`.
`popLeastFrequent()` removes and returns the `(key, value)` pair that would
be evicted next, without counting an eviction or firing the callback, which
is handy for draining a cache into a slower tier. `eraseIf(pred)` removes
every entry whose `(key, value)` matches, keeping the use counts of the rest,
just like `LRUCache::eraseIf`.
`take(k)` removes an entry and returns its value moved out instead of
copied, again without counting an eviction or firing the callback.

```cpp
lru::LFUCache<int, int> c(2);
c.put(1, 1); c.put(2, 2);
c.get(1);      // 1 used twice, 2 once
c.put(3, 3);   // evicts 2
```

No dependencies beyond the standard library.

## Build & test

```sh
make          # builds build/cache_sim and runs the tests
make test     # builds build/tests and runs it
make clean
```

## Example: cache simulator

`examples/cache_sim.cpp` replays a whitespace-separated trace of keys and
reports how each capacity would perform:

```sh
$ echo "a b c a d a b e a b" | ./build/cache_sim 2 3
requests: 10
capacity 2: 1 hits, 9 misses, 7 evictions, hit rate 10.0%
capacity 3: 4 hits, 6 misses, 3 evictions, hit rate 40.0%
```

`--policy=lfu` replays the trace through `LFUCache` instead, and
`--policy=both` prints LRU and LFU results side by side:

```sh
$ echo "a b c a d a b e a b" | ./build/cache_sim --policy=both 2
requests: 10
lru capacity 2: 1 hits, 9 misses, 7 evictions, hit rate 10.0%
lfu capacity 2: 2 hits, 8 misses, 6 evictions, hit rate 20.0%
```

`--warmup=N` still replays the first `N` requests (so the cache starts
full) but leaves them out of the counts, which keeps cold-start misses from
dragging down the hit rate of long traces:

```sh
$ echo "a b c a d a b e a b" | ./build/cache_sim --warmup=3 3
requests: 10 (3 warm-up, not counted)
capacity 3: 4 hits, 3 misses, 3 evictions, hit rate 57.1%
```

Or without make:

```sh
g++ -std=c++17 -Wall -Wextra -Iinclude tests/tests.cpp -o tests_bin -pthread && ./tests_bin
```

## Layout

```
include/lru_cache.hpp              the cache (header-only)
include/concurrent_lru_cache.hpp   mutex-guarded wrapper
include/ttl_lru_cache.hpp          LRU cache with per-entry expiry
include/lfu_cache.hpp              least-frequently-used cache
examples/cache_sim.cpp             trace-driven LRU/LFU hit-rate simulator
tests/tests.cpp                    minimal self-contained test runner
```
