/*
 * Approach: One pass. Keep the max of the current left part and the max seen
 * overall. When an element is smaller than the left max, the left part must
 * extend to include it, so the left max becomes the overall max.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int partitionDisjoint(vector<int>& nums) {
        int leftMax = nums[0], allMax = nums[0], len = 1;
        for (int i = 1; i < (int)nums.size(); ++i) {
            allMax = max(allMax, nums[i]);
            if (nums[i] < leftMax) {
                len = i + 1;
                leftMax = allMax;
            }
        }
        return len;
    }
};
