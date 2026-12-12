/*
 * Approach: dp[i] = nums[i] + max(dp[i-k..i-1]). Maintain the indices of the
 * window in a monotonic deque whose dp values decrease from front to back,
 * so the front is always the window maximum.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    int maxResult(vector<int>& nums, int k) {
        int n = nums.size();
        vector<int> dp(n);
        dp[0] = nums[0];
        deque<int> dq{0};
        for (int i = 1; i < n; ++i) {
            if (dq.front() < i - k) dq.pop_front();
            dp[i] = nums[i] + dp[dq.front()];
            while (!dq.empty() && dp[dq.back()] <= dp[i]) dq.pop_back();
            dq.push_back(i);
        }
        return dp[n - 1];
    }
};
