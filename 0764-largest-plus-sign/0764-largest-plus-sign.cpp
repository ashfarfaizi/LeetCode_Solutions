/*
 * Approach: DP with four directional sweeps. dp[r][c] starts at n (or 0 for
 * a mine) and is lowered to the run length of consecutive 1s ending at (r,c)
 * from each of the four directions. The plus order at a cell is the minimum
 * of those four arm lengths; the answer is the maximum over all cells.
 *
 * Time:  O(n^2)
 * Space: O(n^2)
 */
class Solution {
public:
    int orderOfLargestPlusSign(int n, vector<vector<int>>& mines) {
        vector<vector<int>> dp(n, vector<int>(n, n));
        for (auto& m : mines) dp[m[0]][m[1]] = 0;

        for (int i = 0; i < n; ++i) {
            int left = 0, right = 0, up = 0, down = 0;
            for (int j = 0, k = n - 1; j < n; ++j, --k) {
                left  = dp[i][j] ? left + 1 : 0;   dp[i][j] = min(dp[i][j], left);
                right = dp[i][k] ? right + 1 : 0;  dp[i][k] = min(dp[i][k], right);
                up    = dp[j][i] ? up + 1 : 0;     dp[j][i] = min(dp[j][i], up);
                down  = dp[k][i] ? down + 1 : 0;   dp[k][i] = min(dp[k][i], down);
            }
        }

        int best = 0;
        for (auto& row : dp)
            for (int v : row) best = max(best, v);
        return best;
    }
};
