/*
 * Approach: greedy. Sort ascending and flip negatives from the smallest up
 * while k lasts. If k is still odd afterwards, flip the element with the
 * smallest absolute value once (it costs the least).
 * Time: O(n log n)   Space: O(1) extra
 */
class Solution {
public:
    int largestSumAfterKNegations(vector<int>& nums, int k) {
        sort(nums.begin(), nums.end());
        for (int i = 0; i < (int)nums.size() && k > 0 && nums[i] < 0; i++, k--)
            nums[i] = -nums[i];
        int sum = 0, mn = INT_MAX;
        for (int x : nums) { sum += x; mn = min(mn, x); }
        return (k % 2) ? sum - 2 * mn : sum;
    }
};
