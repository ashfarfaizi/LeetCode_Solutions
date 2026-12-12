/*
 * Approach: First flood-fill every land cell connected to the border, since
 * those islands can never be closed. Every island that is still left is
 * surrounded by water, so count the remaining islands with another flood
 * fill, sinking each one as it is counted.
 *
 * Time:  O(m * n)
 * Space: O(m * n) recursion stack in the worst case
 */
class Solution {
    void sink(vector<vector<int>>& g, int r, int c) {
        if (r < 0 || c < 0 || r >= (int)g.size() || c >= (int)g[0].size() || g[r][c] != 0) return;
        g[r][c] = 1;
        sink(g, r + 1, c);
        sink(g, r - 1, c);
        sink(g, r, c + 1);
        sink(g, r, c - 1);
    }

public:
    int closedIsland(vector<vector<int>>& grid) {
        int m = grid.size(), n = grid[0].size();
        for (int r = 0; r < m; ++r) {
            sink(grid, r, 0);
            sink(grid, r, n - 1);
        }
        for (int c = 0; c < n; ++c) {
            sink(grid, 0, c);
            sink(grid, m - 1, c);
        }
        int count = 0;
        for (int r = 1; r < m - 1; ++r)
            for (int c = 1; c < n - 1; ++c)
                if (grid[r][c] == 0) {
                    ++count;
                    sink(grid, r, c);
                }
        return count;
    }
};
