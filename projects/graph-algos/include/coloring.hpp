#pragma once

#include <set>
#include <stdexcept>
#include <vector>

#include "graph.hpp"

namespace ga {

// A proper vertex colouring: colour[v] in 0..count-1 and no edge joins two
// vertices of the same colour.
struct Coloring {
    std::vector<int> color;
    int count = 0;
};

// DSatur heuristic (Brelaz 1979): repeatedly colour the uncoloured vertex
// with the most distinct neighbour colours (saturation), breaking ties by
// higher degree and then smaller id, using the smallest free colour. Exact on
// bipartite graphs, cycles and wheels; a good upper bound on the chromatic
// number in general. O(V^2 + E). Throws on directed graphs or self-loops
// (a vertex adjacent to itself cannot be properly coloured).
inline Coloring dsatur_coloring(const Graph& g) {
    if (g.directed()) throw std::invalid_argument("dsatur_coloring: graph must be undirected");
    int n = g.size();
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u))
            if (e.to == u) throw std::invalid_argument("dsatur_coloring: self-loop");

    Coloring c;
    c.color.assign(n, -1);
    std::vector<std::set<int>> seen(n);  // distinct colours around each vertex
    for (int step = 0; step < n; ++step) {
        int pick = -1;
        for (int v = 0; v < n; ++v) {
            if (c.color[v] != -1) continue;
            if (pick == -1 || seen[v].size() > seen[pick].size() ||
                (seen[v].size() == seen[pick].size() &&
                 g.neighbors(v).size() > g.neighbors(pick).size()))
                pick = v;
        }
        int col = 0;
        for (int used : seen[pick]) {  // sets iterate in increasing order
            if (used != col) break;
            ++col;
        }
        c.color[pick] = col;
        if (col + 1 > c.count) c.count = col + 1;
        for (const auto& e : g.neighbors(pick)) seen[e.to].insert(col);
    }
    return c;
}

// True if colour is a proper colouring of the undirected graph g.
inline bool is_proper_coloring(const Graph& g, const std::vector<int>& color) {
    if (static_cast<int>(color.size()) != g.size()) return false;
    for (int u = 0; u < g.size(); ++u) {
        if (color[u] < 0) return false;
        for (const auto& e : g.neighbors(u))
            if (color[e.to] == color[u]) return false;
    }
    return true;
}

}  // namespace ga
