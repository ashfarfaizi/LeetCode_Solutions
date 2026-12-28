/*
 * Approach: dp[i][j] = best dot product using a non-empty pair of
 * subsequences from nums1[0..i) and nums2[0..j). Either pair the last two
 * elements (alone, or appended to dp[i-1][j-1] if that helps), or skip
 * one of them. Initialise with -infinity so at least one pair is taken.
 * Time: O(m*n)  Space: O(m*n)
 */
class Solution {
public:
    int maxDotProduct(vector<int>& nums1, vector<int>& nums2) {
        int m = nums1.size(), n = nums2.size();
        const int NEG = INT_MIN / 2;
        vector<vector<int>> dp(m + 1, vector<int>(n + 1, NEG));
        for (int i = 1; i <= m; ++i)
            for (int j = 1; j <= n; ++j) {
                int prod = nums1[i - 1] * nums2[j - 1];
                int take = prod + max(0, dp[i - 1][j - 1]);
                dp[i][j] = max({take, dp[i - 1][j], dp[i][j - 1]});
            }
        return dp[m][n];
    }
};
