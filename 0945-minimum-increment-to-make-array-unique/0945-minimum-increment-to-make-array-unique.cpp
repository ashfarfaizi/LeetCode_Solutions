/*
 * Approach: Greedy after sorting. Walk the sorted array keeping the smallest
 * value the next element is allowed to take (`next`). Each element is raised
 * to max(itself, next), paying the difference, and next becomes that + 1.
 * Time: O(n log n)  Space: O(1) extra (sort in place)
 */
class Solution {
public:
    int minIncrementForUnique(vector<int>& nums) {
        sort(nums.begin(), nums.end());
        long long moves = 0;
        int next = 0;
        for (int x : nums) {
            if (x < next) moves += next - x;
            next = max(next, x) + 1;
        }
        return (int)moves;
    }
};
