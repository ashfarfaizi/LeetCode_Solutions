/*
 * Approach: Backtracking DFS. Start a DFS from every non-zero cell; while
 * exploring, temporarily zero out the current cell so it is not revisited,
 * collect the best continuation from its 4 neighbours, then restore it.
 *
 * Time:  O(k * 3^k) where k <= 25 is the number of gold cells
 *        (each step has at most 3 unvisited directions).
 * Space: O(k) recursion depth.
 */
class Solution {
    int dfs(vector<vector<int>>& grid, int r, int c) {
        if (r < 0 || c < 0 || r >= (int)grid.size() || c >= (int)grid[0].size() || grid[r][c] == 0)
            return 0;
        int gold = grid[r][c];
        grid[r][c] = 0;
        int best = max({dfs(grid, r + 1, c), dfs(grid, r - 1, c),
                        dfs(grid, r, c + 1), dfs(grid, r, c - 1)});
        grid[r][c] = gold;
        return gold + best;
    }

public:
    int getMaximumGold(vector<vector<int>>& grid) {
        int ans = 0;
        for (int r = 0; r < (int)grid.size(); ++r)
            for (int c = 0; c < (int)grid[0].size(); ++c)
                if (grid[r][c] != 0)
                    ans = max(ans, dfs(grid, r, c));
        return ans;
    }
};
