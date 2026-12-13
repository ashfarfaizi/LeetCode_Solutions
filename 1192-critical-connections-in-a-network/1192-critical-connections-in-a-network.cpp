/*
 * Approach: Tarjan's bridge-finding algorithm. DFS assigns each vertex a
 * discovery time and a low-link value: the earliest discovery time reachable
 * from its subtree using at most one back edge. Tree edge (u, v) is a bridge
 * exactly when low[v] > disc[u]. The DFS is iterative (explicit stack) so very
 * deep graphs cannot overflow the call stack.
 *
 * Time:  O(V + E)
 * Space: O(V + E)
 */
class Solution {
public:
    vector<vector<int>> criticalConnections(int n, vector<vector<int>>& connections) {
        vector<vector<pair<int, int>>> adj(n);  // (neighbor, edge id)
        for (int e = 0; e < (int)connections.size(); ++e) {
            adj[connections[e][0]].emplace_back(connections[e][1], e);
            adj[connections[e][1]].emplace_back(connections[e][0], e);
        }

        vector<int> disc(n, -1), low(n, 0), parentEdge(n, -1);
        vector<size_t> iter(n, 0);
        vector<vector<int>> bridges;
        int timer = 0;

        for (int root = 0; root < n; ++root) {
            if (disc[root] != -1) continue;
            vector<int> stack{root};
            disc[root] = low[root] = timer++;
            while (!stack.empty()) {
                int u = stack.back();
                if (iter[u] < adj[u].size()) {
                    auto [v, e] = adj[u][iter[u]++];
                    if (e == parentEdge[u]) continue;
                    if (disc[v] == -1) {
                        parentEdge[v] = e;
                        disc[v] = low[v] = timer++;
                        stack.push_back(v);
                    } else {
                        low[u] = min(low[u], disc[v]);
                    }
                } else {
                    stack.pop_back();
                    if (!stack.empty()) {
                        int p = stack.back();
                        low[p] = min(low[p], low[u]);
                        if (low[u] > disc[p]) bridges.push_back({p, u});
                    }
                }
            }
        }
        return bridges;
    }
};
