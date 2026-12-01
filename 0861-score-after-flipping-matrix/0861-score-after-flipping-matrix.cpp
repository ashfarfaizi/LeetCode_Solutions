/*
 * Approach: Greedy. The leading bit outweighs all lower bits combined, so
 * (conceptually) flip each row so its first bit is 1. Then for every column,
 * count ones after that row normalisation and take max(ones, m - ones),
 * flipping the column if that helps.
 * Time: O(m * n)  Space: O(1)
 */
class Solution {
public:
    int matrixScore(vector<vector<int>>& grid) {
        int m = grid.size(), n = grid[0].size();
        int total = m * (1 << (n - 1));
        for (int j = 1; j < n; ++j) {
            int ones = 0;
            for (int i = 0; i < m; ++i)
                ones += grid[i][j] == grid[i][0];  // bit after making row start with 1
            total += max(ones, m - ones) * (1 << (n - 1 - j));
        }
        return total;
    }
};
