/*
 * Approach: BFS over states (row, col, obstacles still removable). Stepping
 * onto an obstacle spends one elimination. best[r][c] stores the most
 * eliminations left with which (r, c) has been reached; a later visit with
 * no more eliminations left can never do better, so it is pruned. If k is at
 * least m + n - 3, the straight Manhattan path is always achievable.
 *
 * Time:  O(m * n * k)
 * Space: O(m * n * k) in the worst case for the queue
 */
class Solution {
public:
    int shortestPath(vector<vector<int>>& grid, int k) {
        int m = grid.size(), n = grid[0].size();
        if (k >= m + n - 3) return m + n - 2;
        vector<vector<int>> best(m, vector<int>(n, -1));
        queue<array<int, 3>> q;  // row, col, eliminations left
        q.push({0, 0, k});
        best[0][0] = k;
        const int dr[] = {1, -1, 0, 0}, dc[] = {0, 0, 1, -1};
        for (int steps = 0; !q.empty(); ++steps) {
            for (int sz = q.size(); sz > 0; --sz) {
                auto [r, c, left] = q.front();
                q.pop();
                if (r == m - 1 && c == n - 1) return steps;
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d], nc = c + dc[d];
                    if (nr < 0 || nr >= m || nc < 0 || nc >= n) continue;
                    int nl = left - grid[nr][nc];
                    if (nl < 0 || nl <= best[nr][nc]) continue;
                    best[nr][nc] = nl;
                    q.push({nr, nc, nl});
                }
            }
        }
        return -1;
    }
};
