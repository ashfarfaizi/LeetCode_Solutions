/*
 * Approach: Counting sort. Values lie in [0, 100], so count occurrences and
 * turn the counts into prefix sums; the number of elements smaller than v
 * is then the prefix sum just before v.
 *
 * Time:  O(n + 101)
 * Space: O(101)
 */
class Solution {
public:
    vector<int> smallerNumbersThanCurrent(vector<int>& nums) {
        array<int, 102> cnt{};
        for (int x : nums) ++cnt[x + 1];
        for (int v = 1; v < 102; ++v) cnt[v] += cnt[v - 1];
        vector<int> res;
        res.reserve(nums.size());
        for (int x : nums) res.push_back(cnt[x]);
        return res;
    }
};
