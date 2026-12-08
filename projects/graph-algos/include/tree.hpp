#pragma once

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace ga {

namespace detail {

// Throws unless g is an undirected tree (connected, n - 1 edges, n >= 1).
inline void require_tree(const Graph& g, const char* who) {
    if (g.directed()) throw std::invalid_argument(std::string(who) + ": graph must be undirected");
    if (g.size() == 0 || g.edge_count() != static_cast<std::size_t>(g.size() - 1))
        throw std::invalid_argument(std::string(who) + ": graph is not a tree");
    std::vector<int> label;
    if (connected_components(g, label) != 1)
        throw std::invalid_argument(std::string(who) + ": graph is not a tree");
}

// Weighted distance from src to every vertex of a tree, plus parent links.
inline std::pair<std::vector<long long>, std::vector<int>> tree_distances(const Graph& g, int src) {
    std::vector<long long> dist(g.size(), 0);
    std::vector<int> parent(g.size(), -1);
    std::vector<int> stack{src};
    parent[src] = src;
    while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        for (const auto& e : g.neighbors(u)) {
            if (parent[e.to] != -1) continue;
            parent[e.to] = u;
            dist[e.to] = dist[u] + e.weight;
            stack.push_back(e.to);
        }
    }
    parent[src] = -1;
    return {dist, parent};
}

}  // namespace detail

// Longest path in a tree with non-negative edge weights, found with the
// classic double sweep (farthest vertex from 0, then farthest from that).
// O(V). Throws std::invalid_argument if g is not an undirected tree or has a
// negative weight.
struct TreeDiameter {
    long long length = 0;
    std::vector<int> vertices;  // one longest path, end to end
};

inline TreeDiameter tree_diameter(const Graph& g) {
    detail::require_tree(g, "tree_diameter");
    for (int u = 0; u < g.size(); ++u)
        for (const auto& e : g.neighbors(u))
            if (e.weight < 0) throw std::invalid_argument("tree_diameter: negative edge weight");

    auto first = detail::tree_distances(g, 0).first;
    int a = static_cast<int>(std::max_element(first.begin(), first.end()) - first.begin());
    auto [dist, parent] = detail::tree_distances(g, a);
    int b = static_cast<int>(std::max_element(dist.begin(), dist.end()) - dist.begin());

    TreeDiameter d;
    d.length = dist[b];
    for (int v = b; v != -1; v = parent[v]) d.vertices.push_back(v);
    return d;
}

// Center(s) of a tree by hop count: the one or two vertices minimising the
// maximum number of edges to any other vertex. Found by peeling leaves layer
// by layer, O(V). Returned in increasing order.
inline std::vector<int> tree_centers(const Graph& g) {
    detail::require_tree(g, "tree_centers");
    int n = g.size();
    if (n == 1) return {0};
    std::vector<int> deg(n), leaves;
    for (int u = 0; u < n; ++u) {
        deg[u] = static_cast<int>(g.neighbors(u).size());
        if (deg[u] == 1) leaves.push_back(u);
    }
    int remaining = n;
    while (remaining > 2) {
        remaining -= static_cast<int>(leaves.size());
        std::vector<int> next;
        for (int leaf : leaves)
            for (const auto& e : g.neighbors(leaf))
                if (--deg[e.to] == 1) next.push_back(e.to);
        leaves.swap(next);
    }
    std::sort(leaves.begin(), leaves.end());
    return leaves;
}

}  // namespace ga
