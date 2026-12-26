/*
 * Approach: The characters we keep form the longest palindromic subsequence;
 * every other character needs a mirrored partner inserted. LPS(s) equals the
 * LCS of s and reverse(s), computed with a rolling 1-D DP row.
 * Answer = n - LPS.
 * Time: O(n^2)  Space: O(n)
 */
class Solution {
public:
    int minInsertions(string s) {
        int n = s.size();
        string r(s.rbegin(), s.rend());
        vector<int> dp(n + 1, 0);
        for (int i = 1; i <= n; ++i) {
            int diag = 0;  // dp[i-1][j-1]
            for (int j = 1; j <= n; ++j) {
                int up = dp[j];
                dp[j] = (s[i - 1] == r[j - 1]) ? diag + 1 : max(dp[j], dp[j - 1]);
                diag = up;
            }
        }
        return n - dp[n];
    }
};
