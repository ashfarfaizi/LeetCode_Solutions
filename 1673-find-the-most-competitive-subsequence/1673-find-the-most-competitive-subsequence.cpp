/*
 * Approach: Greedy monotonic stack. Scan left to right; while the stack top
 * is larger than the current value and enough elements remain to still
 * fill k slots, pop it. Push the current value if the stack has room.
 *
 * Time:  O(n) - each element is pushed and popped at most once.
 * Space: O(k) for the result.
 */
class Solution {
public:
    vector<int> mostCompetitive(vector<int>& nums, int k) {
        vector<int> stack;
        int n = int(nums.size());
        for (int i = 0; i < n; ++i) {
            while (!stack.empty() && stack.back() > nums[i] &&
                   int(stack.size()) - 1 + (n - i) >= k)
                stack.pop_back();
            if (int(stack.size()) < k) stack.push_back(nums[i]);
        }
        return stack;
    }
};
