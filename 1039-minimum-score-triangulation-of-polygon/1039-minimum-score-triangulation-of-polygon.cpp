/*
 * Approach: Interval DP. dp[i][j] is the minimum score to triangulate the
 * sub-polygon of vertices i..j. The edge (i, j) belongs to exactly one
 * triangle (i, k, j) with i < k < j, which splits the rest into two
 * independent sub-polygons:
 *   dp[i][j] = min over k of dp[i][k] + dp[k][j] + v[i]*v[k]*v[j]
 *
 * Time:  O(n^3)
 * Space: O(n^2)
 */
class Solution {
public:
    int minScoreTriangulation(vector<int>& values) {
        int n = values.size();
        vector<vector<int>> dp(n, vector<int>(n, 0));
        for (int len = 3; len <= n; ++len) {
            for (int i = 0; i + len - 1 < n; ++i) {
                int j = i + len - 1;
                dp[i][j] = INT_MAX;
                for (int k = i + 1; k < j; ++k) {
                    int cost = dp[i][k] + dp[k][j] + values[i] * values[k] * values[j];
                    dp[i][j] = min(dp[i][j], cost);
                }
            }
        }
        return dp[0][n - 1];
    }
};
