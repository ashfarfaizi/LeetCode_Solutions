#pragma once

#include <algorithm>
#include <deque>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace ga {

constexpr long long INF = std::numeric_limits<long long>::max() / 4;

struct ShortestPaths {
    std::vector<long long> dist;  // INF when unreachable
    std::vector<int> parent;      // -1 for the source / unreachable vertices

    bool reachable(int v) const { return dist.at(v) != INF; }

    // Vertices on the shortest path from the source to v (empty if unreachable).
    std::vector<int> path_to(int v) const {
        std::vector<int> path;
        if (!reachable(v)) return path;
        for (int cur = v; cur != -1; cur = parent[cur]) path.push_back(cur);
        std::reverse(path.begin(), path.end());
        return path;
    }
};

// Dijkstra with a binary heap. Requires non-negative edge weights.
inline ShortestPaths dijkstra(const Graph& g, int src) {
    ShortestPaths sp{std::vector<long long>(g.size(), INF), std::vector<int>(g.size(), -1)};
    g.neighbors(src);  // validates src
    using Item = std::pair<long long, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
    sp.dist[src] = 0;
    pq.push({0, src});
    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (d != sp.dist[u]) continue;  // stale heap entry
        for (const auto& e : g.neighbors(u)) {
            if (e.weight < 0) throw std::invalid_argument("dijkstra: negative edge weight");
            long long nd = d + e.weight;
            if (nd < sp.dist[e.to]) {
                sp.dist[e.to] = nd;
                sp.parent[e.to] = u;
                pq.push({nd, e.to});
            }
        }
    }
    return sp;
}

// Result of widest_path: for every vertex, the largest bottleneck (minimum
// edge weight along the path) over all paths from the source.
struct WidestPaths {
    int source = -1;
    std::vector<long long> width;  // INF for the source, meaningless if unreachable
    std::vector<int> parent;       // -1 for the source / unreachable vertices

    bool reachable(int v) const { return v == source || parent.at(v) != -1; }

    // Vertices on one widest path from the source to v (empty if unreachable).
    std::vector<int> path_to(int v) const {
        std::vector<int> path;
        if (!reachable(v)) return path;
        for (int cur = v; cur != -1; cur = parent[cur]) path.push_back(cur);
        std::reverse(path.begin(), path.end());
        return path;
    }
};

// Maximum-bottleneck ("widest") paths from src: Dijkstra with a max-heap
// where a path's value is its smallest edge weight, O((V + E) log V). Useful
// for the most bandwidth between two routers or the heaviest truck that can
// cross a road network. Any edge weights are allowed, including negative.
inline WidestPaths widest_path(const Graph& g, int src) {
    g.neighbors(src);  // validates src
    constexpr long long NONE = std::numeric_limits<long long>::min();
    WidestPaths wp{src, std::vector<long long>(g.size(), NONE), std::vector<int>(g.size(), -1)};
    std::vector<bool> done(g.size(), false);
    std::priority_queue<std::pair<long long, int>> pq;  // max-heap by width
    wp.width[src] = INF;
    pq.push({INF, src});
    while (!pq.empty()) {
        auto [w, u] = pq.top();
        pq.pop();
        if (done[u]) continue;
        done[u] = true;
        for (const auto& e : g.neighbors(u)) {
            long long nw = std::min(w, e.weight);
            if (!done[e.to] && nw > wp.width[e.to]) {
                wp.width[e.to] = nw;
                wp.parent[e.to] = u;
                pq.push({nw, e.to});
            }
        }
    }
    return wp;
}

struct PointToPoint {
    long long cost;          // total weight of the path
    std::vector<int> path;   // src ... dst inclusive
    std::size_t expanded;    // vertices popped and expanded (search effort)
};

// A* search from src to dst. `h(v)` must never overestimate the remaining
// cost from v to dst (admissible); then the returned path is optimal. With a
// consistent heuristic each vertex is expanded at most once, and h == 0
// degenerates to Dijkstra that stops early at dst. Requires non-negative
// edge weights. Returns nullopt when dst is unreachable.
template <typename Heuristic>
std::optional<PointToPoint> astar(const Graph& g, int src, int dst, Heuristic h) {
    g.neighbors(src);  // validates src
    g.neighbors(dst);  // validates dst
    std::vector<long long> best(g.size(), INF);
    std::vector<int> parent(g.size(), -1);
    using Item = std::pair<long long, int>;  // (g + h, vertex)
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
    best[src] = 0;
    open.push({static_cast<long long>(h(src)), src});
    std::size_t expanded = 0;
    while (!open.empty()) {
        auto [f, u] = open.top();
        open.pop();
        if (f - static_cast<long long>(h(u)) != best[u]) continue;  // stale entry
        if (u == dst) {
            std::vector<int> path;
            for (int cur = dst; cur != -1; cur = parent[cur]) path.push_back(cur);
            std::reverse(path.begin(), path.end());
            return PointToPoint{best[dst], std::move(path), expanded};
        }
        ++expanded;
        for (const auto& e : g.neighbors(u)) {
            if (e.weight < 0) throw std::invalid_argument("astar: negative edge weight");
            long long nd = best[u] + e.weight;
            if (nd < best[e.to]) {
                best[e.to] = nd;
                parent[e.to] = u;
                open.push({nd + static_cast<long long>(h(e.to)), e.to});
            }
        }
    }
    return std::nullopt;
}

// 0-1 BFS: shortest paths when every edge weight is 0 or 1, in O(V + E)
// using a deque instead of a heap (0-edges go to the front, 1-edges to the
// back). Throws if any reachable edge has another weight.
inline ShortestPaths zero_one_bfs(const Graph& g, int src) {
    ShortestPaths sp{std::vector<long long>(g.size(), INF), std::vector<int>(g.size(), -1)};
    g.neighbors(src);  // validates src
    std::deque<int> dq;
    sp.dist[src] = 0;
    dq.push_back(src);
    while (!dq.empty()) {
        int u = dq.front();
        dq.pop_front();
        for (const auto& e : g.neighbors(u)) {
            if (e.weight != 0 && e.weight != 1)
                throw std::invalid_argument("zero_one_bfs: edge weight must be 0 or 1");
            long long nd = sp.dist[u] + e.weight;
            if (nd < sp.dist[e.to]) {
                sp.dist[e.to] = nd;
                sp.parent[e.to] = u;
                if (e.weight == 0) dq.push_front(e.to);
                else dq.push_back(e.to);
            }
        }
    }
    return sp;
}

// Bellman-Ford: handles negative weights. Sets has_negative_cycle when a
// negative cycle is reachable from src (distances are then not meaningful).
// Intended for directed graphs; an undirected negative edge is itself a cycle.
inline ShortestPaths bellman_ford(const Graph& g, int src, bool& has_negative_cycle) {
    int n = g.size();
    ShortestPaths sp{std::vector<long long>(n, INF), std::vector<int>(n, -1)};
    g.neighbors(src);
    sp.dist[src] = 0;
    has_negative_cycle = false;
    for (int round = 0; round < n; ++round) {
        bool changed = false;
        for (int u = 0; u < n; ++u) {
            if (sp.dist[u] == INF) continue;
            for (const auto& e : g.neighbors(u)) {
                if (sp.dist[u] + e.weight < sp.dist[e.to]) {
                    sp.dist[e.to] = sp.dist[u] + e.weight;
                    sp.parent[e.to] = u;
                    changed = true;
                }
            }
        }
        if (!changed) return sp;
        if (round == n - 1) has_negative_cycle = true;  // n-th round still relaxed
    }
    return sp;
}

struct AllPairs {
    std::vector<std::vector<long long>> dist;  // INF when unreachable
    std::vector<std::vector<int>> next;        // next hop on a shortest path, -1 if none
    bool has_negative_cycle = false;

    // Vertices on a shortest path from u to v (empty if unreachable or if a
    // negative cycle makes the path undefined).
    std::vector<int> path(int u, int v) const {
        std::vector<int> p;
        if (has_negative_cycle || dist.at(u).at(v) == INF) return p;
        p.push_back(u);
        while (u != v) {
            u = next[u][v];
            p.push_back(u);
        }
        return p;
    }
};

// Floyd-Warshall all-pairs shortest paths, O(V^3) time and O(V^2) memory.
// Negative edges are allowed; a negative cycle sets has_negative_cycle.
inline AllPairs floyd_warshall(const Graph& g) {
    int n = g.size();
    AllPairs ap{std::vector<std::vector<long long>>(n, std::vector<long long>(n, INF)),
                std::vector<std::vector<int>>(n, std::vector<int>(n, -1))};
    for (int u = 0; u < n; ++u) {
        ap.dist[u][u] = 0;
        ap.next[u][u] = u;
        for (const auto& e : g.neighbors(u)) {
            if (e.weight < ap.dist[u][e.to]) {
                ap.dist[u][e.to] = e.weight;
                ap.next[u][e.to] = e.to;
            }
        }
    }
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i) {
            if (ap.dist[i][k] == INF) continue;
            for (int j = 0; j < n; ++j) {
                if (ap.dist[k][j] == INF) continue;
                long long nd = ap.dist[i][k] + ap.dist[k][j];
                if (nd < ap.dist[i][j]) {
                    ap.dist[i][j] = nd;
                    ap.next[i][j] = ap.next[i][k];
                }
            }
        }
    for (int u = 0; u < n; ++u)
        if (ap.dist[u][u] < 0) ap.has_negative_cycle = true;
    return ap;
}

// Johnson's algorithm: all-pairs shortest paths for sparse graphs with
// negative edges, in O(V * E log V) instead of Floyd-Warshall's O(V^3).
// Bellman-Ford from a virtual source gives potentials h with
// w(u,v) + h[u] - h[v] >= 0; Dijkstra then runs from every vertex on the
// reweighted graph and distances are shifted back. Returns the same AllPairs
// shape as floyd_warshall. If a negative cycle exists anywhere,
// has_negative_cycle is set and every distance is left at INF.
inline AllPairs johnson(const Graph& g) {
    int n = g.size();
    AllPairs ap{std::vector<std::vector<long long>>(n, std::vector<long long>(n, INF)),
                std::vector<std::vector<int>>(n, std::vector<int>(n, -1))};

    // Potentials: every vertex starts at 0, as if joined by a 0-weight edge
    // from a virtual source. A relaxation in round n means a negative cycle.
    std::vector<long long> h(n, 0);
    for (int round = 0; round <= n; ++round) {
        bool changed = false;
        for (int u = 0; u < n; ++u)
            for (const auto& e : g.neighbors(u))
                if (h[u] + e.weight < h[e.to]) {
                    h[e.to] = h[u] + e.weight;
                    changed = true;
                }
        if (!changed) break;
        if (round == n) {
            ap.has_negative_cycle = true;
            return ap;
        }
    }

    Graph reweighted(n, true);
    for (int u = 0; u < n; ++u)
        for (const auto& e : g.neighbors(u))
            reweighted.add_edge(u, e.to, e.weight + h[u] - h[e.to]);

    for (int s = 0; s < n; ++s) {
        ShortestPaths sp = dijkstra(reweighted, s);
        std::vector<int>& next = ap.next[s];
        next[s] = s;
        for (int v = 0; v < n; ++v) {
            if (sp.dist[v] == INF) continue;
            ap.dist[s][v] = sp.dist[v] - h[s] + h[v];
            // First hop from s towards v: climb the Dijkstra tree until we
            // reach s's child (or a vertex whose first hop is already known).
            std::vector<int> chain;
            int x = v;
            while (next[x] == -1 && sp.parent[x] != s) {
                chain.push_back(x);
                x = sp.parent[x];
            }
            int hop = next[x] != -1 ? next[x] : x;
            if (x != s) next[x] = hop;
            for (int y : chain) next[y] = hop;
        }
    }
    return ap;
}

}  // namespace ga
