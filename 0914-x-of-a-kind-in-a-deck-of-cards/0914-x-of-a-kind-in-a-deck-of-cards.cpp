/*
 * Approach: Count how often each value appears. A valid group size must
 * divide every count, so the deck can be partitioned exactly when the gcd
 * of all counts is at least 2.
 *
 * Time:  O(n log C) - counting plus gcd over the distinct counts.
 * Space: O(n)       - the frequency map.
 */
class Solution {
public:
    bool hasGroupsSizeX(vector<int>& deck) {
        unordered_map<int, int> freq;
        for (int v : deck) ++freq[v];
        int g = 0;
        for (const auto& [value, cnt] : freq) g = gcd(g, cnt);
        return g >= 2;
    }
};
