/*
 * Approach: multi-source BFS from every water cell (height 0). The height of
 * each land cell is its BFS distance to the nearest water, which satisfies
 * the "adjacent cells differ by at most 1" rule and is the largest possible
 * assignment, so it maximises the highest peak.
 *
 * Time:  O(m * n)
 * Space: O(m * n)
 */
class Solution {
public:
    vector<vector<int>> highestPeak(vector<vector<int>>& isWater) {
        int m = isWater.size(), n = isWater[0].size();
        vector<vector<int>> height(m, vector<int>(n, -1));
        queue<pair<int, int>> q;
        for (int r = 0; r < m; ++r)
            for (int c = 0; c < n; ++c)
                if (isWater[r][c]) {
                    height[r][c] = 0;
                    q.push({r, c});
                }
        const int dr[] = {1, -1, 0, 0}, dc[] = {0, 0, 1, -1};
        while (!q.empty()) {
            auto [r, c] = q.front();
            q.pop();
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= m || nc < 0 || nc >= n || height[nr][nc] != -1) continue;
                height[nr][nc] = height[r][c] + 1;
                q.push({nr, nc});
            }
        }
        return height;
    }
};
