/*
 * Approach: Prefix sums with a frequency table. For each prefix sum p, the
 * number of subarrays ending here with sum goal equals how many earlier
 * prefixes equal p - goal. Prefix sums are bounded by n, so a vector works.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int numSubarraysWithSum(vector<int>& nums, int goal) {
        vector<int> seen(nums.size() + 1, 0);
        seen[0] = 1;
        int prefix = 0, count = 0;
        for (int x : nums) {
            prefix += x;
            if (prefix >= goal) count += seen[prefix - goal];
            ++seen[prefix];
        }
        return count;
    }
};
