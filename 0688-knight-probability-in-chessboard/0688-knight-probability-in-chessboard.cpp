/*
 * Approach: DP over moves. dp[r][c] is the probability the knight is on
 * (r, c) after the current number of moves while never having left the
 * board. Each step spreads every cell's probability evenly over its 8 knight
 * moves, dropping any that land off the board. The answer is the sum after
 * k steps.
 * Time: O(k * n^2), Space: O(n^2)
 */
class Solution {
public:
    double knightProbability(int n, int k, int row, int column) {
        static const int dr[8] = {1, 1, -1, -1, 2, 2, -2, -2};
        static const int dc[8] = {2, -2, 2, -2, 1, -1, 1, -1};
        vector<vector<double>> dp(n, vector<double>(n, 0.0));
        dp[row][column] = 1.0;
        for (int step = 0; step < k; ++step) {
            vector<vector<double>> next(n, vector<double>(n, 0.0));
            for (int r = 0; r < n; ++r)
                for (int c = 0; c < n; ++c) {
                    if (dp[r][c] == 0.0) continue;
                    for (int d = 0; d < 8; ++d) {
                        int nr = r + dr[d], nc = c + dc[d];
                        if (nr >= 0 && nr < n && nc >= 0 && nc < n)
                            next[nr][nc] += dp[r][c] / 8.0;
                    }
                }
            dp = move(next);
        }
        double total = 0.0;
        for (const auto& line : dp)
            for (double p : line) total += p;
        return total;
    }
};
