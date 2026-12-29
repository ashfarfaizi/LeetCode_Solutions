#pragma once

#include <algorithm>
#include <optional>
#include <queue>
#include <stdexcept>
#include <vector>

#include "graph.hpp"

namespace ga {

// Kahn's algorithm. Returns a topological order of a directed graph, or
// std::nullopt if the graph contains a cycle. Among vertices that become
// ready at the same time, smaller ids come first (deterministic output).
inline std::optional<std::vector<int>> topological_sort(const Graph& g) {
    if (!g.directed()) throw std::invalid_argument("topological_sort: graph must be directed");
    int n = g.size();
    std::vector<int> indeg(n, 0);
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u)) ++indeg[e.to];

    std::priority_queue<int, std::vector<int>, std::greater<int>> ready;
    for (int u = 0; u < n; ++u)
        if (indeg[u] == 0) ready.push(u);

    std::vector<int> order;
    order.reserve(n);
    while (!ready.empty()) {
        int u = ready.top();
        ready.pop();
        order.push_back(u);
        for (const auto& e : g.neighbors(u))
            if (--indeg[e.to] == 0) ready.push(e.to);
    }
    if (static_cast<int>(order.size()) != n) return std::nullopt;
    return order;
}

inline bool has_cycle(const Graph& g) { return !topological_sort(g).has_value(); }

// Returns one directed cycle as its vertices in edge order (the last vertex
// has an edge back to the first), or std::nullopt for a DAG. A self-loop is
// reported as a one-vertex cycle. Iterative three-colour DFS started from
// vertices in id order, so the result is deterministic. O(V + E).
inline std::optional<std::vector<int>> find_directed_cycle(const Graph& g) {
    if (!g.directed()) throw std::invalid_argument("find_directed_cycle: graph must be directed");
    const int n = g.size();
    enum Colour : char { White, Grey, Black };
    std::vector<char> colour(n, White);
    std::vector<int> parent(n, -1);
    std::vector<std::size_t> next(n, 0);
    for (int s = 0; s < n; ++s) {
        if (colour[s] != White) continue;
        std::vector<int> stack{s};
        colour[s] = Grey;
        while (!stack.empty()) {
            int u = stack.back();
            const auto& nb = g.neighbors(u);
            if (next[u] == nb.size()) {
                colour[u] = Black;
                stack.pop_back();
                continue;
            }
            int v = nb[next[u]++].to;
            if (colour[v] == White) {
                parent[v] = u;
                colour[v] = Grey;
                stack.push_back(v);
            } else if (colour[v] == Grey) {
                // Back edge u -> v: walk the DFS tree from u up to v.
                std::vector<int> cycle;
                for (int x = u; x != v; x = parent[x]) cycle.push_back(x);
                cycle.push_back(v);
                std::reverse(cycle.begin(), cycle.end());
                return cycle;
            }
        }
    }
    return std::nullopt;
}

// Layered topological order of a directed graph: level 0 holds the
// vertices with no incoming edges, and level k holds those whose
// predecessors all sit in levels < k (so each vertex lands at its longest
// hop distance from a source). Every level can run in parallel once the
// previous ones are done, and levels.size() is the minimum number of
// rounds. Vertices within a level are sorted by id. O(V + E); returns
// std::nullopt if the graph contains a cycle.
inline std::optional<std::vector<std::vector<int>>> topological_levels(const Graph& g) {
    if (!g.directed()) throw std::invalid_argument("topological_levels: graph must be directed");
    int n = g.size();
    std::vector<int> indeg(n, 0);
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u)) ++indeg[e.to];

    std::vector<std::vector<int>> levels;
    std::vector<int> current;
    for (int u = 0; u < n; ++u)
        if (indeg[u] == 0) current.push_back(u);
    int placed = 0;
    while (!current.empty()) {
        std::vector<int> next;
        for (int u : current)
            for (const auto& e : g.neighbors(u))
                if (--indeg[e.to] == 0) next.push_back(e.to);
        placed += static_cast<int>(current.size());
        levels.push_back(std::move(current));
        std::sort(next.begin(), next.end());
        current = std::move(next);
    }
    if (placed != n) return std::nullopt;
    return levels;
}

// Heaviest path in a DAG (the "critical path" of a task graph): dynamic
// programming over a topological order, O(V + E). Weights may be negative.
// A path may start and end at any vertex, so the empty single-vertex path
// (length 0) is always a candidate. Returns std::nullopt if g has a cycle.
struct LongestPath {
    long long length = 0;
    std::vector<int> vertices;  // the path itself, in order (empty if n == 0)
};

inline std::optional<LongestPath> longest_path_dag(const Graph& g) {
    auto order = topological_sort(g);  // also rejects undirected graphs
    if (!order) return std::nullopt;
    int n = g.size();
    LongestPath best;
    if (n == 0) return best;
    std::vector<long long> dist(n, 0);  // best path ending at v
    std::vector<int> parent(n, -1);
    for (int u : *order)
        for (const auto& e : g.neighbors(u))
            if (dist[u] + e.weight > dist[e.to]) {
                dist[e.to] = dist[u] + e.weight;
                parent[e.to] = u;
            }
    int end = 0;
    for (int v = 1; v < n; ++v)
        if (dist[v] > dist[end]) end = v;
    best.length = dist[end];
    for (int v = end; v != -1; v = parent[v]) best.vertices.push_back(v);
    std::reverse(best.vertices.begin(), best.vertices.end());
    return best;
}

// Number of distinct directed paths from src to every vertex of a DAG, by
// dynamic programming over a topological order in O(V + E). Parallel edges
// give distinct paths; src itself is reached by the single empty path.
// Counts wrap modulo 2^64 if they overflow. Returns std::nullopt if g has a
// cycle (the count would be infinite).
inline std::optional<std::vector<unsigned long long>> count_paths_dag(const Graph& g, int src) {
    auto order = topological_sort(g);  // also rejects undirected graphs
    g.neighbors(src);                  // validates src
    if (!order) return std::nullopt;
    std::vector<unsigned long long> ways(g.size(), 0);
    ways[src] = 1;
    for (int u : *order) {
        if (ways[u] == 0) continue;
        for (const auto& e : g.neighbors(u)) ways[e.to] += ways[u];
    }
    return ways;
}

}  // namespace ga
