/*
 * Approach: Keep only the prefix value modulo 5. Appending bit b maps
 * value v to 2v + b, and the same holds modulo 5, so the remainder never
 * overflows no matter how long the array is.
 *
 * Time:  O(n) - one pass over the bits.
 * Space: O(1) - besides the output array.
 */
class Solution {
public:
    vector<bool> prefixesDivBy5(vector<int>& nums) {
        vector<bool> ans;
        ans.reserve(nums.size());
        int rem = 0;
        for (int b : nums) {
            rem = (rem * 2 + b) % 5;
            ans.push_back(rem == 0);
        }
        return ans;
    }
};
