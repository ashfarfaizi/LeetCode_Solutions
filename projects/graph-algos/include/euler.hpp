#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace ga {

// Eulerian path via Hierholzer's algorithm: a walk that uses every edge
// exactly once. Works for directed and undirected graphs, including
// self-loops and parallel edges.
//
// Returns the sequence of vertices visited (edge_count() + 1 entries), or
// std::nullopt when no such walk exists (wrong degree balance, or edges in
// more than one connected piece). When an Eulerian circuit exists the walk
// starts and ends at the smallest vertex with an edge. A graph with no
// edges yields {0} (or {} when it has no vertices).
inline std::optional<std::vector<int>> eulerian_path(const Graph& g) {
    const int n = g.size();
    if (n == 0) return std::vector<int>{};

    // Rebuild an edge list with ids so each undirected edge is used once.
    std::vector<std::pair<int, int>> edges;
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u))
            if (g.directed() || u <= e.to) edges.push_back({u, e.to});
    if (edges.empty()) return std::vector<int>{0};

    std::vector<std::vector<std::pair<int, int>>> adj(n);  // (to, edge id)
    std::vector<int> out(n, 0), in(n, 0);
    for (int id = 0; id < static_cast<int>(edges.size()); ++id) {
        auto [u, v] = edges[id];
        adj[u].push_back({v, id});
        ++out[u];
        ++in[v];
        if (!g.directed() && u != v) adj[v].push_back({u, id});
    }

    int start = -1;
    if (g.directed()) {
        int starts = 0, ends = 0;
        for (int u = 0; u < n; ++u) {
            int d = out[u] - in[u];
            if (d == 1) { ++starts; start = u; }
            else if (d == -1) ++ends;
            else if (d != 0) return std::nullopt;
        }
        if (starts > 1 || starts != ends) return std::nullopt;
        if (starts == 0) start = -1;
    } else {
        int odd = 0, first_odd = -1;
        for (int u = 0; u < n; ++u) {
            int deg = out[u] + in[u];  // a self-loop counts twice
            if (deg % 2) { if (first_odd < 0) first_odd = u; ++odd; }
        }
        if (odd != 0 && odd != 2) return std::nullopt;
        start = first_odd;
    }
    if (start < 0)
        for (int u = 0; u < n && start < 0; ++u)
            if (!adj[u].empty()) start = u;

    std::vector<bool> used(edges.size(), false);
    std::vector<std::size_t> next(n, 0);
    std::vector<int> stack{start}, path;
    while (!stack.empty()) {
        int u = stack.back();
        while (next[u] < adj[u].size() && used[adj[u][next[u]].second]) ++next[u];
        if (next[u] == adj[u].size()) {
            path.push_back(u);
            stack.pop_back();
        } else {
            auto [v, id] = adj[u][next[u]++];
            used[id] = true;
            stack.push_back(v);
        }
    }
    if (path.size() != edges.size() + 1) return std::nullopt;  // disconnected
    return std::vector<int>(path.rbegin(), path.rend());
}

}  // namespace ga
