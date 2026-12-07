/*
 * Approach: Removing from both ends leaves a contiguous middle subarray
 * whose sum is total - x. Minimising removals means maximising that middle
 * window; since all values are positive, a sliding window finds the longest
 * subarray with exactly that sum.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int minOperations(vector<int>& nums, int x) {
        long long target = accumulate(nums.begin(), nums.end(), 0LL) - x;
        if (target < 0) return -1;

        int n = int(nums.size()), longest = -1, left = 0;
        long long window = 0;
        for (int right = 0; right < n; ++right) {
            window += nums[right];
            while (window > target) window -= nums[left++];
            if (window == target) longest = max(longest, right - left + 1);
        }
        return longest == -1 ? -1 : n - longest;
    }
};
