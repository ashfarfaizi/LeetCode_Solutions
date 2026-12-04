/*
 * Approach: dp[i][d] = length of the longest arithmetic subsequence ending
 * at index i with common difference d (shifted by +500 to stay non-negative,
 * since values lie in [0, 500]). For each pair j < i extend dp[j][d].
 * Time: O(n^2)  Space: O(n * 1001)
 */
class Solution {
public:
    int longestArithSeqLength(vector<int>& nums) {
        int n = nums.size(), best = 2;
        vector<vector<int>> dp(n, vector<int>(1001, 0));
        for (int i = 1; i < n; ++i) {
            for (int j = 0; j < i; ++j) {
                int d = nums[i] - nums[j] + 500;
                dp[i][d] = max(dp[i][d], (dp[j][d] ? dp[j][d] : 1) + 1);
                best = max(best, dp[i][d]);
            }
        }
        return best;
    }
};
