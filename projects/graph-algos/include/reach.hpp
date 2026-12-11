#pragma once

#include <queue>
#include <vector>

#include "graph.hpp"

namespace ga {

// Reachability matrix: reach[u][v] is true when v can be reached from u by
// following edges (every vertex reaches itself). One BFS per vertex, so
// O(V * (V + E)) time and O(V^2) space. Works for directed and undirected
// graphs; for undirected graphs it is the "same component" relation.
inline std::vector<std::vector<bool>> transitive_closure(const Graph& g) {
    const int n = g.size();
    std::vector<std::vector<bool>> reach(n, std::vector<bool>(n, false));
    std::queue<int> q;
    for (int s = 0; s < n; ++s) {
        std::vector<bool>& row = reach[s];
        row[s] = true;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const auto& e : g.neighbors(u)) {
                if (!row[e.to]) {
                    row[e.to] = true;
                    q.push(e.to);
                }
            }
        }
    }
    return reach;
}

}  // namespace ga
