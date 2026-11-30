/*
 * Approach: Sliding window containing at most one zero. The window length
 * minus one (the element we delete) is a candidate answer.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int longestSubarray(vector<int>& nums) {
        int left = 0, zeros = 0, best = 0;
        for (int right = 0; right < (int)nums.size(); ++right) {
            if (nums[right] == 0) ++zeros;
            while (zeros > 1) if (nums[left++] == 0) --zeros;
            best = max(best, right - left);
        }
        return best;
    }
};
