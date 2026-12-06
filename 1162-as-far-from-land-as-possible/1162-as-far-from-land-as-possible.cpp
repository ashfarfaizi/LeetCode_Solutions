/*
 * Approach: Multi-source BFS. Seed the queue with every land cell and expand
 * outward level by level over water cells, recording the distance in place.
 * The last level reached is the largest distance from any water cell to its
 * nearest land. If the grid is all land or all water, return -1.
 *
 * Time:  O(n^2)
 * Space: O(n^2) - the BFS queue.
 */
class Solution {
public:
    int maxDistance(vector<vector<int>>& grid) {
        int n = grid.size();
        queue<pair<int, int>> q;
        for (int r = 0; r < n; ++r)
            for (int c = 0; c < n; ++c)
                if (grid[r][c] == 1) q.push({r, c});

        if (q.empty() || (int)q.size() == n * n) return -1;

        static const int dr[4] = {1, -1, 0, 0};
        static const int dc[4] = {0, 0, 1, -1};
        int best = -1;
        while (!q.empty()) {
            auto [r, c] = q.front();
            q.pop();
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nc < 0 || nr >= n || nc >= n || grid[nr][nc] != 0) continue;
                grid[nr][nc] = grid[r][c] + 1;  // land is 1, so distance = value - 1
                best = max(best, grid[nr][nc] - 1);
                q.push({nr, nc});
            }
        }
        return best;
    }
};
