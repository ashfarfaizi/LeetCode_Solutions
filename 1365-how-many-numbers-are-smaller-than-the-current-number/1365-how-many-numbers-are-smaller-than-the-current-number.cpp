/*
 * Approach: Values are in [0, 100], so build a counting array and take
 * prefix sums; the answer for value v is the number of values below v.
 * Time: O(n + 101)  Space: O(101)
 */
class Solution {
public:
    vector<int> smallerNumbersThanCurrent(vector<int>& nums) {
        vector<int> cnt(102, 0);
        for (int x : nums) ++cnt[x + 1];
        for (int i = 1; i < 102; ++i) cnt[i] += cnt[i - 1];
        vector<int> res;
        res.reserve(nums.size());
        for (int x : nums) res.push_back(cnt[x]);
        return res;
    }
};
