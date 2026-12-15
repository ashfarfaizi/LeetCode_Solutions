/*
 * Approach: Separate chaining. A fixed number of buckets (a prime, to spread
 * keys evenly) each hold a small list of keys; a key lives in bucket
 * key % BUCKETS. add/remove/contains only scan that one bucket.
 *
 * Time:  O(n / B) average per operation (B = number of buckets)
 * Space: O(B + n)
 */
class MyHashSet {
    static constexpr int BUCKETS = 10007;
    vector<list<int>> table;

    list<int>& bucket(int key) { return table[key % BUCKETS]; }

public:
    MyHashSet() : table(BUCKETS) {}

    void add(int key) {
        auto& b = bucket(key);
        if (find(b.begin(), b.end(), key) == b.end()) b.push_back(key);
    }

    void remove(int key) {
        bucket(key).remove(key);
    }

    bool contains(int key) {
        auto& b = bucket(key);
        return find(b.begin(), b.end(), key) != b.end();
    }
};
