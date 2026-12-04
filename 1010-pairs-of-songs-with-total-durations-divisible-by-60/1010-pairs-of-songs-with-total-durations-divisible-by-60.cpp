/*
 * Approach: Bucket durations by remainder mod 60. For each song with
 * remainder r, it pairs with every earlier song whose remainder is
 * (60 - r) % 60, so add that bucket's count before recording r.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int numPairsDivisibleBy60(vector<int>& time) {
        int cnt[60] = {0};
        int pairs = 0;
        for (int t : time) {
            int r = t % 60;
            pairs += cnt[(60 - r) % 60];
            ++cnt[r];
        }
        return pairs;
    }
};
