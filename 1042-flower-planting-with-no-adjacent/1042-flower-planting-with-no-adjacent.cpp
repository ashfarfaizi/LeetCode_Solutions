/*
 * Approach: greedy colouring. Each garden has at most 3 neighbours, so among
 * 4 flower types at least one is always free; give each garden in order the
 * smallest type not used by an already-planted neighbour.
 * Time: O(n + m)   Space: O(n + m)
 */
class Solution {
public:
    vector<int> gardenNoAdj(int n, vector<vector<int>>& paths) {
        vector<vector<int>> adj(n);
        for (auto& p : paths) {
            adj[p[0] - 1].push_back(p[1] - 1);
            adj[p[1] - 1].push_back(p[0] - 1);
        }
        vector<int> color(n, 0);
        for (int u = 0; u < n; u++) {
            bool used[5] = {};
            for (int v : adj[u]) used[color[v]] = true;
            for (int c = 1; c <= 4; c++)
                if (!used[c]) { color[u] = c; break; }
        }
        return color;
    }
};
