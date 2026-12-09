/*
 * Approach: the number of subarrays with exactly k odd numbers equals
 * atMost(k) - atMost(k - 1), where atMost(k) counts subarrays with at most k
 * odd numbers using a sliding window: for every right end, all starts from
 * the window's left edge up to right are valid.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int numberOfSubarrays(vector<int>& nums, int k) {
        return atMost(nums, k) - atMost(nums, k - 1);
    }

private:
    int atMost(const vector<int>& nums, int k) {
        if (k < 0) return 0;
        int left = 0, odd = 0, count = 0;
        for (int right = 0; right < (int)nums.size(); ++right) {
            odd += nums[right] & 1;
            while (odd > k) odd -= nums[left++] & 1;
            count += right - left + 1;
        }
        return count;
    }
};
