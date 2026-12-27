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

// Number of vertices in each vertex's subtree when the tree is rooted at
// root (so the result at root is size()). Iterative, O(V). Throws
// std::invalid_argument if g is not an undirected tree and std::out_of_range
// if root is not a vertex.
inline std::vector<int> subtree_sizes(const Graph& g, int root = 0) {
    detail::require_tree(g, "subtree_sizes");
    if (root < 0 || root >= g.size()) throw std::out_of_range("vertex out of range");
    const int n = g.size();
    std::vector<int> parent(n, -1), order, size(n, 1);
    order.reserve(n);
    std::vector<int> stack{root};
    parent[root] = root;
    while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (parent[e.to] != -1) continue;
            parent[e.to] = u;
            stack.push_back(e.to);
        }
    }
    // Children appear after their parent in DFS order, so a reverse sweep
    // finishes every child before adding it into its parent.
    for (int i = n - 1; i > 0; --i) size[parent[order[i]]] += size[order[i]];
    return size;
}

// Centroid(s) of a tree: the one or two vertices whose removal leaves no
// component with more than size() / 2 vertices. Unlike tree_centers this
// balances vertex counts, not distances, which is what divide-and-conquer
// on trees needs. O(V). Returned in increasing order.
inline std::vector<int> tree_centroids(const Graph& g) {
    detail::require_tree(g, "tree_centroids");
    const int n = g.size();
    const std::vector<int> size = subtree_sizes(g, 0);
    std::vector<int> out;
    for (int u = 0; u < n; ++u) {
        // Rooted at 0, a neighbour is u's child exactly when its subtree is
        // smaller than u's; the parent side holds the remaining n - size[u].
        int largest = n - size[u];
        for (const auto& e : g.neighbors(u))
            if (size[e.to] < size[u]) largest = std::max(largest, size[e.to]);
        if (2 * largest <= n) out.push_back(u);
    }
    return out;
}

// Sum of weighted path lengths from each vertex to every other vertex of an
// undirected tree (out[u] = sum over v of dist(u, v)). Re-rooting DP: one
// pass gets the answer at vertex 0 and the subtree sizes, a second pass
// moves the root across each edge (u, c, w), where the c side gets w closer
// and the other n - size[c] vertices get w farther. O(V). The vertex with
// the smallest value is a weighted median of the tree.
inline std::vector<long long> sum_of_distances(const Graph& g) {
    detail::require_tree(g, "sum_of_distances");
    const int n = g.size();
    std::vector<int> parent(n, -1), order, size(n, 1);
    std::vector<long long> pw(n, 0), down(n, 0);  // pw: weight to parent
    order.reserve(n);
    std::vector<int> stack{0};
    parent[0] = 0;
    while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (parent[e.to] != -1) continue;
            parent[e.to] = u;
            pw[e.to] = e.weight;
            stack.push_back(e.to);
        }
    }
    // down[u]: total distance from u to the vertices in its own subtree.
    for (int i = n - 1; i > 0; --i) {
        int c = order[i], u = parent[c];
        size[u] += size[c];
        down[u] += down[c] + pw[c] * size[c];
    }
    std::vector<long long> out(n, 0);
    out[0] = down[0];
    for (int i = 1; i < n; ++i) {
        int c = order[i];
        out[c] = out[parent[c]] + pw[c] * (n - 2LL * size[c]);
    }
    return out;
}

// Maximum independent set of an undirected tree: the largest set of
// vertices with no two adjacent. Tree DP over a DFS order, where take[u] /
// skip[u] are the best sizes in u's subtree with u in / out of the set; the
// set is rebuilt top-down. O(V). Returned in increasing order. Throws
// std::invalid_argument if g is not an undirected tree.
inline std::vector<int> tree_max_independent_set(const Graph& g) {
    detail::require_tree(g, "tree_max_independent_set");
    const int n = g.size();
    std::vector<int> parent(n, -1), order;
    order.reserve(n);
    std::vector<int> stack{0};
    parent[0] = 0;
    while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (parent[e.to] != -1) continue;
            parent[e.to] = u;
            stack.push_back(e.to);
        }
    }
    std::vector<int> take(n, 1), skip(n, 0);
    for (int i = n - 1; i > 0; --i) {
        int c = order[i], u = parent[c];
        take[u] += skip[c];
        skip[u] += std::max(take[c], skip[c]);
    }
    // Parents precede children in order, so each choice is known in time.
    std::vector<char> in(n, 0);
    in[0] = take[0] >= skip[0];
    for (int i = 1; i < n; ++i) {
        int c = order[i];
        in[c] = !in[parent[c]] && take[c] >= skip[c];
    }
    std::vector<int> out;
    for (int u = 0; u < n; ++u)
        if (in[u]) out.push_back(u);
    return out;
}

// Minimum dominating set of an undirected tree: the smallest set of
// vertices such that every vertex is in the set or adjacent to one. Greedy
// over a DFS order from the leaves up: whenever a vertex is still not
// dominated once its children are done, its parent (or the vertex itself,
// at the root) joins the set, which is always an optimal choice on a tree.
// O(V). Returned in increasing order. Throws std::invalid_argument if g is
// not an undirected tree.
inline std::vector<int> tree_min_dominating_set(const Graph& g) {
    detail::require_tree(g, "tree_min_dominating_set");
    const int n = g.size();
    std::vector<int> parent(n, -1), order;
    order.reserve(n);
    std::vector<int> stack{0};
    parent[0] = 0;
    while (!stack.empty()) {
        int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (const auto& e : g.neighbors(u)) {
            if (parent[e.to] != -1) continue;
            parent[e.to] = u;
            stack.push_back(e.to);
        }
    }
    std::vector<char> in(n, 0), dominated(n, 0);
    auto pick = [&](int v) {
        in[v] = 1;
        dominated[v] = 1;
        for (const auto& e : g.neighbors(v)) dominated[e.to] = 1;
    };
    // Children follow parents in order, so walking it backwards finishes
    // every subtree before its root is examined.
    for (int i = n - 1; i >= 0; --i) {
        int u = order[i];
        if (!dominated[u]) pick(parent[u]);  // parent[0] == 0
    }
    std::vector<int> out;
    for (int u = 0; u < n; ++u)
        if (in[u]) out.push_back(u);
    return out;
}

}  // namespace ga
