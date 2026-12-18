/*
 * Approach: the repeated value fills half the array, so two copies of it
 * must sit within distance 3 of each other somewhere. Check neighbours at
 * offsets 1, 2 and 3.
 * Time: O(n), Space: O(1).
 */
class Solution {
public:
    int repeatedNTimes(vector<int>& nums) {
        int n = nums.size();
        for (int k = 1; k <= 3; ++k)
            for (int i = 0; i + k < n; ++i)
                if (nums[i] == nums[i + k]) return nums[i];
        return -1;
    }
};
