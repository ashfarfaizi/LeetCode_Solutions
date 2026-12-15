/*
 * Approach: Separate chaining with a prime number of buckets. Each bucket is a
 * list of (key, value) pairs; put updates in place when the key already
 * exists, otherwise appends. get/remove scan only the key's bucket.
 *
 * Time:  O(n / B) average per operation (B = number of buckets)
 * Space: O(B + n)
 */
class MyHashMap {
    static constexpr int BUCKETS = 10007;
    vector<list<pair<int, int>>> table;

    list<pair<int, int>>& bucket(int key) { return table[key % BUCKETS]; }

public:
    MyHashMap() : table(BUCKETS) {}

    void put(int key, int value) {
        auto& b = bucket(key);
        for (auto& [k, v] : b) {
            if (k == key) { v = value; return; }
        }
        b.emplace_back(key, value);
    }

    int get(int key) {
        for (auto& [k, v] : bucket(key))
            if (k == key) return v;
        return -1;
    }

    void remove(int key) {
        bucket(key).remove_if([key](const pair<int, int>& p) { return p.first == key; });
    }
};
