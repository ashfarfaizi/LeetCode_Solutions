/*
 * Approach: Monotonic stack. Push indices forming a strictly decreasing
 * prefix sequence (only these can be the best left end). Then scan j from
 * the right and pop while nums[stack.top()] <= nums[j], recording widths.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int maxWidthRamp(vector<int>& nums) {
        int n = nums.size();
        vector<int> st;
        for (int i = 0; i < n; ++i)
            if (st.empty() || nums[i] < nums[st.back()]) st.push_back(i);
        int best = 0;
        for (int j = n - 1; j >= 0 && !st.empty(); --j) {
            while (!st.empty() && nums[st.back()] <= nums[j]) {
                best = max(best, j - st.back());
                st.pop_back();
            }
        }
        return best;
    }
};
