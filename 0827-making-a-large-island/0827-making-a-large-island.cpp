/*
 * Approach: Label every island with an id (starting at 2) and record its
 * area. For each 0 cell, sum the areas of the distinct islands touching it
 * plus one. If there are no zeros, the whole grid is one island.
 * Time: O(n^2)  Space: O(n^2)
 */
class Solution {
public:
    int largestIsland(vector<vector<int>>& grid) {
        int n = grid.size();
        const int dr[4] = {1, -1, 0, 0}, dc[4] = {0, 0, 1, -1};
        vector<int> area(2, 0);
        int id = 2, best = 0;
        for (int r = 0; r < n; ++r)
            for (int c = 0; c < n; ++c) {
                if (grid[r][c] != 1) continue;
                int sz = 0;
                vector<pair<int,int>> st{{r, c}};
                grid[r][c] = id;
                while (!st.empty()) {
                    auto [x, y] = st.back(); st.pop_back();
                    ++sz;
                    for (int k = 0; k < 4; ++k) {
                        int nx = x + dr[k], ny = y + dc[k];
                        if (nx >= 0 && ny >= 0 && nx < n && ny < n && grid[nx][ny] == 1) {
                            grid[nx][ny] = id;
                            st.push_back({nx, ny});
                        }
                    }
                }
                area.push_back(sz);
                best = max(best, sz);
                ++id;
            }
        for (int r = 0; r < n; ++r)
            for (int c = 0; c < n; ++c) {
                if (grid[r][c] != 0) continue;
                int seen[4], m = 0, total = 1;
                for (int k = 0; k < 4; ++k) {
                    int nx = r + dr[k], ny = c + dc[k];
                    if (nx < 0 || ny < 0 || nx >= n || ny >= n) continue;
                    int g = grid[nx][ny];
                    if (g < 2 || find(seen, seen + m, g) != seen + m) continue;
                    seen[m++] = g;
                    total += area[g];
                }
                best = max(best, total);
            }
        return best;
    }
};
