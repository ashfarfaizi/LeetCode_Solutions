/*
 * Approach: After sorting, an optimal choice adds k to some prefix and
 * subtracts k from the remaining suffix. For each split point i the new max
 * is max(a[i] + k, a[n-1] - k) and the new min is min(a[0] + k, a[i+1] - k).
 * Start from the no-split answer a[n-1] - a[0] and take the best.
 * Time: O(n log n)  Space: O(1) extra (besides sorting)
 */
class Solution {
public:
    int smallestRangeII(vector<int>& nums, int k) {
        sort(nums.begin(), nums.end());
        int n = nums.size();
        int best = nums[n - 1] - nums[0];
        for (int i = 0; i + 1 < n; ++i) {
            int hi = max(nums[i] + k, nums[n - 1] - k);
            int lo = min(nums[0] + k, nums[i + 1] - k);
            best = min(best, hi - lo);
        }
        return best;
    }
};
