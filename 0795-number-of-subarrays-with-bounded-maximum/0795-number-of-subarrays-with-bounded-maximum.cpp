/*
 * Approach: Single pass. Track the last index holding a value above right
 * (subarrays can't cross it) and the last index holding a value in
 * [left, right]. Every subarray ending at i whose start lies after the last
 * "too big" index and at or before the last "in range" index is valid, so
 * add max(0, lastInRange - lastTooBig) at each step.
 * Time: O(n), Space: O(1)
 */
class Solution {
public:
    int numSubarrayBoundedMax(vector<int>& nums, int left, int right) {
        int lastTooBig = -1, lastInRange = -1, total = 0;
        for (int i = 0; i < (int)nums.size(); ++i) {
            if (nums[i] > right) lastTooBig = i;
            if (nums[i] >= left) lastInRange = i;
            total += max(0, lastInRange - lastTooBig);
        }
        return total;
    }
};
