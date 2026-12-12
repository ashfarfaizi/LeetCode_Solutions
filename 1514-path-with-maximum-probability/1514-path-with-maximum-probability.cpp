/*
 * Approach: Dijkstra with a max-heap. Multiplying by probabilities in [0, 1]
 * never increases a path's value, so the first time a node is popped its
 * probability is final, just like shortest distances with non-negative
 * weights.
 *
 * Time:  O((n + E) log E)
 * Space: O(n + E)
 */
class Solution {
public:
    double maxProbability(int n, vector<vector<int>>& edges, vector<double>& succProb,
                          int start_node, int end_node) {
        vector<vector<pair<int, double>>> adj(n);
        for (int i = 0; i < (int)edges.size(); ++i) {
            adj[edges[i][0]].push_back({edges[i][1], succProb[i]});
            adj[edges[i][1]].push_back({edges[i][0], succProb[i]});
        }
        vector<double> best(n, 0.0);
        best[start_node] = 1.0;
        priority_queue<pair<double, int>> pq;
        pq.push({1.0, start_node});
        while (!pq.empty()) {
            auto [p, u] = pq.top();
            pq.pop();
            if (u == end_node) return p;
            if (p < best[u]) continue;
            for (auto [v, w] : adj[u]) {
                if (p * w > best[v]) {
                    best[v] = p * w;
                    pq.push({best[v], v});
                }
            }
        }
        return 0.0;
    }
};
