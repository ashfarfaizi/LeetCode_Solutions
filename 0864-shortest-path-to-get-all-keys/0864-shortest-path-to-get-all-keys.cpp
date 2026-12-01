/*
 * Approach: BFS over states (row, col, keyMask). With at most 6 keys there are
 * 64 masks, so the state space is m * n * 64. A lock is passable only if its
 * key bit is set; picking up a key ORs its bit into the mask. The first time
 * the mask equals "all keys" gives the shortest distance.
 * Time: O(m * n * 2^K)  Space: O(m * n * 2^K)
 */
class Solution {
public:
    int shortestPathAllKeys(vector<string>& grid) {
        int m = grid.size(), n = grid[0].size(), keys = 0, sr = 0, sc = 0;
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j) {
                char c = grid[i][j];
                if (c == '@') { sr = i; sc = j; }
                else if (islower(c)) keys = max(keys, c - 'a' + 1);
            }
        int full = (1 << keys) - 1;
        vector<vector<vector<char>>> seen(m, vector<vector<char>>(n, vector<char>(1 << keys, 0)));
        queue<array<int, 3>> q;
        q.push({sr, sc, 0});
        seen[sr][sc][0] = 1;
        const int dr[] = {1, -1, 0, 0}, dc[] = {0, 0, 1, -1};
        for (int steps = 0; !q.empty(); ++steps) {
            for (int sz = q.size(); sz > 0; --sz) {
                auto [r, c, mask] = q.front(); q.pop();
                if (mask == full) return steps;
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d], nc = c + dc[d];
                    if (nr < 0 || nc < 0 || nr >= m || nc >= n) continue;
                    char ch = grid[nr][nc];
                    if (ch == '#') continue;
                    if (isupper(ch) && !(mask >> (ch - 'A') & 1)) continue;
                    int nm = islower(ch) ? mask | 1 << (ch - 'a') : mask;
                    if (!seen[nr][nc][nm]) { seen[nr][nc][nm] = 1; q.push({nr, nc, nm}); }
                }
            }
        }
        return -1;
    }
};
