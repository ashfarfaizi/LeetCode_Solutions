/*
 * Approach: Build a directed graph with an edge i -> j when bomb j lies
 * within bomb i's radius (dx^2 + dy^2 <= r_i^2, in 64-bit to avoid
 * overflow). The edge is not symmetric. Run a BFS from each bomb and keep
 * the largest number of reachable bombs.
 * Time: O(n^3) worst case (n BFS over O(n^2) edges)  Space: O(n^2)
 */
class Solution {
public:
    int maximumDetonation(vector<vector<int>>& bombs) {
        int n = bombs.size();
        vector<vector<int>> adj(n);
        for (int i = 0; i < n; ++i) {
            long long r = bombs[i][2];
            for (int j = 0; j < n; ++j) {
                if (i == j) continue;
                long long dx = bombs[i][0] - bombs[j][0];
                long long dy = bombs[i][1] - bombs[j][1];
                if (dx * dx + dy * dy <= r * r) adj[i].push_back(j);
            }
        }
        int best = 0;
        for (int s = 0; s < n; ++s) {
            vector<bool> seen(n, false);
            queue<int> q;
            q.push(s);
            seen[s] = true;
            int count = 0;
            while (!q.empty()) {
                int u = q.front(); q.pop();
                ++count;
                for (int v : adj[u]) {
                    if (!seen[v]) {
                        seen[v] = true;
                        q.push(v);
                    }
                }
            }
            best = max(best, count);
        }
        return best;
    }
};
