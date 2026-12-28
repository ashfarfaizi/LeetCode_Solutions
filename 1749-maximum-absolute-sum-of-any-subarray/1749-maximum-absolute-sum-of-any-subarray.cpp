/*
 * Approach: Every subarray sum is a difference of two prefix sums, so the
 * best absolute sum is max(prefix) - min(prefix), with prefix 0 included.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxAbsoluteSum(vector<int>& nums) {
        int pre = 0, hi = 0, lo = 0;
        for (int x : nums) {
            pre += x;
            hi = max(hi, pre);
            lo = min(lo, pre);
        }
        return hi - lo;
    }
};
