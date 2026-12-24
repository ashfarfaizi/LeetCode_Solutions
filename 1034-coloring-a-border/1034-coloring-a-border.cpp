/*
 * Approach: BFS over the component from (row, col), marking visited cells.
 * A cell is on the border if any of its four neighbours is off-grid or has
 * a different original color. Collect border cells first and recolor them
 * at the end so the original colors are still available during the search.
 *
 * Time:  O(m * n) - each cell is processed at most once.
 * Space: O(m * n) - visited flags and the queue.
 */
class Solution {
public:
    vector<vector<int>> colorBorder(vector<vector<int>>& grid, int row, int col, int color) {
        const int m = grid.size(), n = grid[0].size();
        const int orig = grid[row][col];
        vector<vector<char>> seen(m, vector<char>(n, 0));
        vector<pair<int, int>> border;
        queue<pair<int, int>> q;
        q.push({row, col});
        seen[row][col] = 1;
        const int dr[4] = {1, -1, 0, 0}, dc[4] = {0, 0, 1, -1};
        while (!q.empty()) {
            auto [r, c] = q.front();
            q.pop();
            bool edge = false;
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= m || nc < 0 || nc >= n || grid[nr][nc] != orig) {
                    edge = true;
                    continue;
                }
                if (!seen[nr][nc]) {
                    seen[nr][nc] = 1;
                    q.push({nr, nc});
                }
            }
            if (edge) border.push_back({r, c});
        }
        for (auto [r, c] : border) grid[r][c] = color;
        return grid;
    }
};
