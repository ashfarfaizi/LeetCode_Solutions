/*
 * Approach: Greedy on absolute value. Process distinct values from smallest
 * |x| to largest; the smallest remaining |x| cannot be anyone's double, so
 * every copy of x must be matched with a copy of 2x. If there are not enough
 * copies of 2x, pairing is impossible.
 *
 * Time:  O(n log n) - sorting the distinct keys.
 * Space: O(n)       - the frequency map and key list.
 */
class Solution {
public:
    bool canReorderDoubled(vector<int>& arr) {
        unordered_map<int, int> freq;
        for (int v : arr) ++freq[v];
        vector<int> keys;
        keys.reserve(freq.size());
        for (const auto& [v, c] : freq) keys.push_back(v);
        sort(keys.begin(), keys.end(), [](int a, int b) { return abs(a) < abs(b); });
        for (int x : keys) {
            int need = freq[x];
            if (need == 0) continue;
            if (x == 0) {
                if (need % 2) return false;
                continue;
            }
            auto it = freq.find(2 * x);
            if (it == freq.end() || it->second < need) return false;
            it->second -= need;
        }
        return true;
    }
};
