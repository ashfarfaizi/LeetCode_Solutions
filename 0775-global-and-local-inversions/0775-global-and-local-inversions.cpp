/*
 * Approach: Every local inversion is also a global one, so the counts are
 * equal iff there is no non-local global inversion, i.e. no i < j - 1 with
 * nums[i] > nums[j]. Scan j from 2 and track the maximum of nums[0..j-2];
 * if it ever exceeds nums[j], the answer is false.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool isIdealPermutation(vector<int>& nums) {
        int prefixMax = -1;
        for (int j = 2; j < (int)nums.size(); ++j) {
            prefixMax = max(prefixMax, nums[j - 2]);
            if (prefixMax > nums[j]) return false;
        }
        return true;
    }
};
