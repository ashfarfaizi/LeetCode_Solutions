/*
 * Approach: check every 3x3 window. A 1..9 magic square must have 5 in the
 * centre, so skip windows without it; then verify the digits are a permutation
 * of 1..9 and all eight lines sum to 15.
 *
 * Time:  O(R * C)
 * Space: O(1)
 */
class Solution {
public:
    int numMagicSquaresInside(vector<vector<int>>& grid) {
        int rows = (int)grid.size(), cols = (int)grid[0].size();
        int count = 0;
        for (int r = 0; r + 2 < rows; ++r)
            for (int c = 0; c + 2 < cols; ++c)
                if (grid[r + 1][c + 1] == 5 && isMagic(grid, r, c)) ++count;
        return count;
    }

private:
    bool isMagic(const vector<vector<int>>& g, int r, int c) {
        int seen = 0;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) {
                int v = g[r + i][c + j];
                if (v < 1 || v > 9 || (seen >> v & 1)) return false;
                seen |= 1 << v;
            }
        for (int i = 0; i < 3; ++i) {
            if (g[r + i][c] + g[r + i][c + 1] + g[r + i][c + 2] != 15) return false;
            if (g[r][c + i] + g[r + 1][c + i] + g[r + 2][c + i] != 15) return false;
        }
        return g[r][c] + g[r + 1][c + 1] + g[r + 2][c + 2] == 15 &&
               g[r][c + 2] + g[r + 1][c + 1] + g[r + 2][c] == 15;
    }
};
