#pragma once

#include <queue>
#include <stdexcept>
#include <vector>

#include "graph.hpp"
#include "topo.hpp"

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

// Transitive reduction of a DAG: the graph with the fewest edges that has
// exactly the same reachability. Edge u -> v is kept only when no other
// successor w of u can reach v. Parallel edges collapse into one, keeping the
// weight of the first. Throws std::invalid_argument for undirected or cyclic
// graphs, where the reduction is not unique. O(V * (V + E)) time.
inline Graph transitive_reduction(const Graph& g) {
    if (!g.directed()) throw std::invalid_argument("transitive_reduction: graph must be directed");
    if (has_cycle(g)) throw std::invalid_argument("transitive_reduction: graph must be acyclic");
    const int n = g.size();
    const auto reach = transitive_closure(g);
    Graph out(n, true);
    std::vector<bool> added(n, false);
    for (int u = 0; u < n; ++u) {
        const auto& succ = g.neighbors(u);
        for (const auto& e : succ) {
            if (added[e.to]) continue;  // parallel edge already handled
            bool redundant = false;
            for (const auto& other : succ) {
                if (other.to != e.to && reach[other.to][e.to]) {
                    redundant = true;
                    break;
                }
            }
            if (!redundant) {
                out.add_edge(u, e.to, e.weight);
                added[e.to] = true;
            }
        }
        for (const auto& e : succ) added[e.to] = false;
    }
    return out;
}

}  // namespace ga
