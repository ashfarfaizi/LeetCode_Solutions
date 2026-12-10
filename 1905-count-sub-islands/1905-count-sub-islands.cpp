/*
 * Approach: DFS each island of grid2. While flooding it, note whether any of
 * its cells is water in grid1; the island counts only if every cell is land
 * in grid1. The whole island is still flooded so it is not revisited.
 *
 * Time:  O(m * n)
 * Space: O(m * n) recursion stack in the worst case
 */
class Solution {
    bool flood(vector<vector<int>>& grid1, vector<vector<int>>& grid2, int r, int c) {
        if (r < 0 || c < 0 || r >= (int)grid2.size() || c >= (int)grid2[0].size() || grid2[r][c] == 0)
            return true;
        grid2[r][c] = 0;
        bool sub = grid1[r][c] == 1;
        sub &= flood(grid1, grid2, r + 1, c);
        sub &= flood(grid1, grid2, r - 1, c);
        sub &= flood(grid1, grid2, r, c + 1);
        sub &= flood(grid1, grid2, r, c - 1);
        return sub;
    }

public:
    int countSubIslands(vector<vector<int>>& grid1, vector<vector<int>>& grid2) {
        int count = 0;
        for (int r = 0; r < (int)grid2.size(); ++r)
            for (int c = 0; c < (int)grid2[0].size(); ++c)
                if (grid2[r][c] == 1 && flood(grid1, grid2, r, c)) ++count;
        return count;
    }
};
