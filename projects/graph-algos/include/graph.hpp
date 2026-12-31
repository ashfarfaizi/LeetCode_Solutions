#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <queue>
#include <stdexcept>
#include <vector>

namespace ga {

// Weighted graph stored as adjacency lists. Vertices are 0..n-1.
// Undirected graphs store each edge in both directions.
class Graph {
public:
    struct Edge {
        int to;
        long long weight;
    };

    explicit Graph(int n, bool directed = false)
        : adj_(check_size(n)), directed_(directed) {}

    int size() const { return static_cast<int>(adj_.size()); }
    bool directed() const { return directed_; }
    std::size_t edge_count() const { return edges_; }

    void add_edge(int u, int v, long long w = 1) {
        check_vertex(u);
        check_vertex(v);
        adj_[u].push_back({v, w});
        if (!directed_ && u != v) adj_[v].push_back({u, w});
        ++edges_;
    }

    const std::vector<Edge>& neighbors(int u) const {
        check_vertex(u);
        return adj_[u];
    }

private:
    std::vector<std::vector<Edge>> adj_;
    bool directed_;
    std::size_t edges_ = 0;

    static std::size_t check_size(int n) {
        if (n < 0) throw std::invalid_argument("graph size must be non-negative");
        return static_cast<std::size_t>(n);
    }
    void check_vertex(int u) const {
        if (u < 0 || u >= size()) throw std::out_of_range("vertex out of range");
    }
};

// Visit order of a breadth-first search starting at src.
inline std::vector<int> bfs_order(const Graph& g, int src) {
    std::vector<bool> seen(g.size(), false);
    std::vector<int> order;
    std::queue<int> q;
    g.neighbors(src);  // validates src
    seen[src] = true;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (!seen[e.to]) {
                seen[e.to] = true;
                q.push(e.to);
            }
        }
    }
    return order;
}

// Unweighted hop distance from src to each vertex (-1 if unreachable).
inline std::vector<int> bfs_distances(const Graph& g, int src) {
    std::vector<int> dist(g.size(), -1);
    std::queue<int> q;
    g.neighbors(src);
    dist[src] = 0;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (const auto& e : g.neighbors(u)) {
            if (dist[e.to] == -1) {
                dist[e.to] = dist[u] + 1;
                q.push(e.to);
            }
        }
    }
    return dist;
}

// Number of distinct shortest (fewest-hop) paths from src to each vertex,
// in one BFS, O(V + E). Edge weights are ignored; parallel edges count as
// different paths. src has 1 (the empty path), unreachable vertices 0.
// Counts wrap modulo 2^64 if they overflow.
inline std::vector<unsigned long long> count_shortest_paths(const Graph& g, int src) {
    std::vector<int> dist(g.size(), -1);
    std::vector<unsigned long long> ways(g.size(), 0);
    std::queue<int> q;
    g.neighbors(src);  // validates src
    dist[src] = 0;
    ways[src] = 1;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (const auto& e : g.neighbors(u)) {
            if (dist[e.to] == -1) {
                dist[e.to] = dist[u] + 1;
                q.push(e.to);
            }
            if (dist[e.to] == dist[u] + 1) ways[e.to] += ways[u];
        }
    }
    return ways;
}

// Hop eccentricity of every vertex: the largest BFS distance from it to any
// other vertex, or -1 if some vertex cannot be reached from it. One BFS per
// vertex, O(V * (V + E)); edge weights are ignored.
inline std::vector<int> eccentricities(const Graph& g) {
    const int n = g.size();
    std::vector<int> ecc(n, 0);
    for (int v = 0; v < n; ++v) {
        for (int d : bfs_distances(g, v)) {
            if (d == -1) {
                ecc[v] = -1;
                break;
            }
            ecc[v] = std::max(ecc[v], d);
        }
    }
    return ecc;
}

// Largest and smallest eccentricity (graph diameter and radius in hops).
// Both are -1 unless every vertex reaches every other (connected, or strongly
// connected when directed); an empty graph has diameter and radius 0.
inline int hop_diameter(const Graph& g) {
    const auto ecc = eccentricities(g);
    if (std::find(ecc.begin(), ecc.end(), -1) != ecc.end()) return -1;
    return ecc.empty() ? 0 : *std::max_element(ecc.begin(), ecc.end());
}

inline int hop_radius(const Graph& g) {
    const auto ecc = eccentricities(g);
    if (std::find(ecc.begin(), ecc.end(), -1) != ecc.end()) return -1;
    return ecc.empty() ? 0 : *std::min_element(ecc.begin(), ecc.end());
}

// Pre-order of an iterative depth-first search that visits neighbours in
// insertion order (matching the recursive formulation).
inline std::vector<int> dfs_order(const Graph& g, int src) {
    std::vector<bool> seen(g.size(), false);
    std::vector<int> order;
    std::vector<std::pair<int, std::size_t>> stack;  // vertex, next edge index
    g.neighbors(src);
    seen[src] = true;
    order.push_back(src);
    stack.push_back({src, 0});
    while (!stack.empty()) {
        auto& [u, i] = stack.back();
        const auto& nb = g.neighbors(u);
        if (i == nb.size()) {
            stack.pop_back();
            continue;
        }
        int v = nb[i++].to;
        if (!seen[v]) {
            seen[v] = true;
            order.push_back(v);
            stack.push_back({v, 0});
        }
    }
    return order;
}

// Label each vertex with its connected component id (undirected sense).
// Returns the number of components; labels are 0..count-1.
inline int connected_components(const Graph& g, std::vector<int>& label) {
    label.assign(g.size(), -1);
    int count = 0;
    for (int s = 0; s < g.size(); ++s) {
        if (label[s] != -1) continue;
        for (int v : bfs_order(g, s)) label[v] = count;
        ++count;
    }
    return count;
}

// Two-colour the graph (undirected sense) with BFS. Returns true and fills
// side with 0/1 per vertex if the graph is bipartite; otherwise returns false
// and side is left empty. Self-loops and odd cycles make it non-bipartite.
inline bool is_bipartite(const Graph& g, std::vector<int>& side) {
    if (g.directed()) throw std::invalid_argument("is_bipartite: graph must be undirected");
    side.assign(g.size(), -1);
    std::queue<int> q;
    for (int s = 0; s < g.size(); ++s) {
        if (side[s] != -1) continue;
        side[s] = 0;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const auto& e : g.neighbors(u)) {
                if (side[e.to] == -1) {
                    side[e.to] = side[u] ^ 1;
                    q.push(e.to);
                } else if (side[e.to] == side[u]) {
                    side.clear();
                    return false;
                }
            }
        }
    }
    return true;
}

// Certificate of non-bipartiteness: one odd cycle of an undirected graph as
// its vertices in edge order (the last vertex is adjacent to the first), or
// std::nullopt if the graph is bipartite. A self-loop is reported as a
// one-vertex cycle. BFS two-colouring; the first edge joining two vertices of
// the same colour has both ends at the same BFS depth, so walking both up the
// BFS tree to their common ancestor closes a cycle of odd length. O(V + E).
inline std::optional<std::vector<int>> find_odd_cycle(const Graph& g) {
    if (g.directed()) throw std::invalid_argument("find_odd_cycle: graph must be undirected");
    const int n = g.size();
    std::vector<int> side(n, -1), parent(n, -1);
    std::queue<int> q;
    for (int s = 0; s < n; ++s) {
        if (side[s] != -1) continue;
        side[s] = 0;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const auto& e : g.neighbors(u)) {
                int v = e.to;
                if (side[v] == -1) {
                    side[v] = side[u] ^ 1;
                    parent[v] = u;
                    q.push(v);
                } else if (side[v] == side[u]) {
                    if (u == v) return std::vector<int>{u};
                    std::vector<int> up_u, up_v;
                    int a = u, b = v;
                    while (a != b) {
                        up_u.push_back(a);
                        up_v.push_back(b);
                        a = parent[a];
                        b = parent[b];
                    }
                    up_u.push_back(a);  // common ancestor
                    up_u.insert(up_u.end(), up_v.rbegin(), up_v.rend());
                    return up_u;
                }
            }
        }
    }
    return std::nullopt;
}

// Girth: length of the shortest cycle of an undirected graph, or -1 if the
// graph is a forest. A self-loop is a cycle of length 1 and a pair of
// parallel edges a cycle of length 2. Otherwise runs a BFS from every vertex,
// O(V * (V + E)); a non-tree edge u-v closes a cycle of length
// dist[u] + dist[v] + 1, and the minimum over all roots is exact.
inline int girth(const Graph& g) {
    if (g.directed()) throw std::invalid_argument("girth: graph must be undirected");
    int n = g.size();
    bool parallel = false;
    for (int u = 0; u < n; ++u) {
        std::vector<int> nb;
        for (const auto& e : g.neighbors(u)) {
            if (e.to == u) return 1;
            nb.push_back(e.to);
        }
        std::sort(nb.begin(), nb.end());
        if (std::adjacent_find(nb.begin(), nb.end()) != nb.end()) parallel = true;
    }
    if (parallel) return 2;

    int best = -1;
    std::vector<int> dist(n), parent(n);
    std::queue<int> q;
    for (int s = 0; s < n; ++s) {
        std::fill(dist.begin(), dist.end(), -1);
        dist[s] = 0;
        parent[s] = -1;
        q = {};
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            if (best != -1 && 2 * dist[u] >= best) break;  // cannot improve
            for (const auto& e : g.neighbors(u)) {
                int v = e.to;
                if (dist[v] == -1) {
                    dist[v] = dist[u] + 1;
                    parent[v] = u;
                    q.push(v);
                } else if (v != parent[u]) {
                    int len = dist[u] + dist[v] + 1;
                    if (best == -1 || len < best) best = len;
                }
            }
        }
    }
    return best;
}

}  // namespace ga
