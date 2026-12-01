#pragma once

#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace ga {

// Result of a maximum bipartite matching. match_left[u] is the right vertex
// paired with left vertex u (or -1), and match_right[v] the left vertex
// paired with right vertex v (or -1).
struct BipartiteMatching {
    int size = 0;
    std::vector<int> match_left;
    std::vector<int> match_right;
};

// Maximum-cardinality bipartite matching with Hopcroft-Karp in
// O(E * sqrt(V)). Left vertices are 0..n_left-1, right vertices are
// 0..n_right-1, and adj[u] lists the right vertices left vertex u may be
// paired with (duplicates are harmless). Each phase BFSes from all free left
// vertices to layer the graph by shortest alternating-path length, then
// DFSes to augment along a maximal set of vertex-disjoint shortest paths.
// Lighter and faster than running MaxFlow on a unit network.
inline BipartiteMatching hopcroft_karp(int n_left, int n_right,
                                       const std::vector<std::vector<int>>& adj) {
    if (n_left < 0 || n_right < 0) throw std::invalid_argument("sizes must be non-negative");
    if (static_cast<int>(adj.size()) != n_left)
        throw std::invalid_argument("hopcroft_karp: adj must have one list per left vertex");
    for (const auto& list : adj)
        for (int v : list)
            if (v < 0 || v >= n_right) throw std::out_of_range("hopcroft_karp: right vertex out of range");

    BipartiteMatching m;
    m.match_left.assign(n_left, -1);
    m.match_right.assign(n_right, -1);
    const int INF_DIST = std::numeric_limits<int>::max();
    std::vector<int> dist(n_left);
    std::vector<std::size_t> it(n_left);  // next edge to try in the DFS

    auto bfs = [&]() {
        std::queue<int> q;
        bool found_free = false;
        for (int u = 0; u < n_left; ++u) {
            if (m.match_left[u] == -1) {
                dist[u] = 0;
                q.push(u);
            } else {
                dist[u] = INF_DIST;
            }
        }
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : adj[u]) {
                int w = m.match_right[v];
                if (w == -1) {
                    found_free = true;  // an augmenting path ends here
                } else if (dist[w] == INF_DIST) {
                    dist[w] = dist[u] + 1;
                    q.push(w);
                }
            }
        }
        return found_free;
    };

    // Iterative DFS along the layered graph to avoid deep recursion on long
    // alternating paths.
    auto augment = [&](int root) {
        std::vector<int> stack{root};
        while (!stack.empty()) {
            int u = stack.back();
            if (it[u] == adj[u].size()) {
                dist[u] = INF_DIST;  // dead end: prune for this phase
                stack.pop_back();
                continue;
            }
            int v = adj[u][it[u]++];
            int w = m.match_right[v];
            if (w == -1) {
                // Flip the path: each stacked left vertex takes the right
                // vertex it reached through (the edge just before it[] advanced).
                for (std::size_t i = stack.size(); i-- > 0;) {
                    int x = stack[i];
                    int y = adj[x][it[x] - 1];
                    m.match_left[x] = y;
                    m.match_right[y] = x;
                }
                return true;
            }
            if (dist[w] == dist[u] + 1) stack.push_back(w);
        }
        return false;
    };

    while (bfs()) {
        std::fill(it.begin(), it.end(), 0);
        for (int u = 0; u < n_left; ++u)
            if (m.match_left[u] == -1 && augment(u)) ++m.size;
    }
    return m;
}

}  // namespace ga
