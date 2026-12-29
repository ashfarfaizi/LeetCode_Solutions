/*
 * Approach: Hash set. Insert every number, then for each positive k check
 * whether -k is also present and keep the largest such k.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int findMaxK(vector<int>& nums) {
        unordered_set<int> seen(nums.begin(), nums.end());
        int best = -1;
        for (int x : nums)
            if (x > best && seen.count(-x)) best = x;
        return best;
    }
};
