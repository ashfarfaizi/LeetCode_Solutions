/*
 * Approach: non-crossing matches between two sequences are exactly a common
 * subsequence, so this is LCS. Rolling 1-D DP over nums2.
 * Time: O(m * n)   Space: O(n)
 */
class Solution {
public:
    int maxUncrossedLines(vector<int>& nums1, vector<int>& nums2) {
        int n = nums2.size();
        vector<int> dp(n + 1, 0);
        for (int a : nums1) {
            int prevDiag = 0;
            for (int j = 1; j <= n; j++) {
                int saved = dp[j];
                dp[j] = (a == nums2[j - 1]) ? prevDiag + 1 : max(dp[j], dp[j - 1]);
                prevDiag = saved;
            }
        }
        return dp[n];
    }
};
