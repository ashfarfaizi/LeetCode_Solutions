/*
 * Approach: Two pointers from both ends. Advance the left pointer past evens
 * and the right pointer past odds; when left sits on an odd and right on an
 * even, swap them. In-place partition, like a single Hoare partition step.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    vector<int> sortArrayByParity(vector<int>& nums) {
        int l = 0, r = (int)nums.size() - 1;
        while (l < r) {
            if (nums[l] % 2 == 0) ++l;
            else if (nums[r] % 2 == 1) --r;
            else swap(nums[l++], nums[r--]);
        }
        return nums;
    }
};
