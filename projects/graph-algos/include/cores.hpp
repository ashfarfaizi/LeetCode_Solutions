#pragma once

#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace ga {

// k-core decomposition of an undirected graph. core[v] is the largest k such
// that v belongs to a subgraph in which every vertex has degree >= k.
// degeneracy is the maximum core number, and order lists vertices in the
// order they were peeled (a degeneracy ordering). Self-loops are ignored;
// parallel edges each count towards the degree.
struct CoreDecomposition {
    std::vector<int> core;
    std::vector<int> order;
    int degeneracy = 0;
};

// Repeatedly removes a vertex of minimum remaining degree using a lazy
// min-heap. O((V + E) log V).
inline CoreDecomposition core_decomposition(const Graph& g) {
    if (g.directed()) throw std::invalid_argument("core_decomposition: graph must be undirected");
    const int n = g.size();
    CoreDecomposition res;
    res.core.assign(n, 0);
    res.order.reserve(n);
    std::vector<int> deg(n, 0);
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u))
            if (e.to != u) ++deg[u];

    using Item = std::pair<int, int>;  // (remaining degree, vertex)
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
    for (int u = 0; u < n; ++u) heap.push({deg[u], u});
    std::vector<bool> removed(n, false);
    int k = 0;
    while (!heap.empty()) {
        auto [d, u] = heap.top();
        heap.pop();
        if (removed[u] || d != deg[u]) continue;  // stale entry
        removed[u] = true;
        if (d > k) k = d;
        res.core[u] = k;
        res.order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (e.to == u || removed[e.to]) continue;
            heap.push({--deg[e.to], e.to});
        }
    }
    res.degeneracy = k;
    return res;
}

// Vertices of the k-core (core number >= k), in increasing order.
inline std::vector<int> k_core(const Graph& g, int k) {
    const CoreDecomposition cd = core_decomposition(g);
    std::vector<int> out;
    for (int v = 0; v < g.size(); ++v)
        if (cd.core[v] >= k) out.push_back(v);
    return out;
}

}  // namespace ga
