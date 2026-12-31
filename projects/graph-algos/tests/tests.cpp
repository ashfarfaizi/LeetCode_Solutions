#include "graph.hpp"
#include "shortest_paths.hpp"
#include "mst.hpp"
#include "topo.hpp"
#include "scc.hpp"
#include "bridges.hpp"
#include "flow.hpp"
#include "lca.hpp"
#include "euler.hpp"
#include "matching.hpp"
#include "cores.hpp"
#include "tree.hpp"
#include "coloring.hpp"
#include "reach.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

static int failures = 0;
static int passed = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (cond) {                                                     \
            ++passed;                                                   \
        } else {                                                        \
            ++failures;                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

static bool throws(const std::function<void()>& f) {
    try {
        f();
    } catch (...) {
        return true;
    }
    return false;
}

static void test_construction() {
    ga::Graph g(4);
    g.add_edge(0, 1);
    g.add_edge(1, 2, 5);
    CHECK(g.size() == 4);
    CHECK(g.edge_count() == 2);
    CHECK(g.neighbors(1).size() == 2);
    CHECK(g.neighbors(2)[0].weight == 5);

    ga::Graph d(3, true);
    d.add_edge(0, 1);
    CHECK(d.neighbors(0).size() == 1);
    CHECK(d.neighbors(1).empty());

    CHECK(throws([&] { g.add_edge(0, 4); }));
    CHECK(throws([] { ga::Graph bad(-1); }));
}

static void test_traversals() {
    // 0 - 1 - 3
    // |   |
    // 2 --+     4 (isolated)
    ga::Graph g(5);
    g.add_edge(0, 1);
    g.add_edge(0, 2);
    g.add_edge(1, 3);
    g.add_edge(1, 2);
    CHECK((ga::bfs_order(g, 0) == std::vector<int>{0, 1, 2, 3}));
    CHECK((ga::dfs_order(g, 0) == std::vector<int>{0, 1, 3, 2}));
    CHECK((ga::bfs_distances(g, 0) == std::vector<int>{0, 1, 1, 2, -1}));
    CHECK((ga::bfs_order(g, 4) == std::vector<int>{4}));

    std::vector<int> label;
    CHECK(ga::connected_components(g, label) == 2);
    CHECK(label[0] == label[3]);
    CHECK(label[4] != label[0]);
}

static void test_dijkstra() {
    ga::Graph g(5, true);
    g.add_edge(0, 1, 4);
    g.add_edge(0, 2, 1);
    g.add_edge(2, 1, 2);
    g.add_edge(1, 3, 1);
    g.add_edge(2, 3, 5);
    auto sp = ga::dijkstra(g, 0);
    CHECK((sp.dist[1] == 3 && sp.dist[3] == 4));
    CHECK((sp.path_to(3) == std::vector<int>{0, 2, 1, 3}));
    CHECK(!sp.reachable(4));
    CHECK(sp.path_to(4).empty());
    CHECK((sp.path_to(0) == std::vector<int>{0}));

    ga::Graph neg(2, true);
    neg.add_edge(0, 1, -1);
    CHECK(throws([&] { ga::dijkstra(neg, 0); }));
}

static void test_bellman_ford() {
    ga::Graph g(4, true);
    g.add_edge(0, 1, 5);
    g.add_edge(0, 2, 2);
    g.add_edge(1, 3, 1);
    g.add_edge(2, 1, -4);
    bool neg = true;
    auto sp = ga::bellman_ford(g, 0, neg);
    CHECK(!neg);
    CHECK((sp.dist[1] == -2 && sp.dist[3] == -1));
    CHECK((sp.path_to(3) == std::vector<int>{0, 2, 1, 3}));

    g.add_edge(3, 2, 1);  // 2 -> 1 -> 3 -> 2 has weight -2
    ga::bellman_ford(g, 0, neg);
    CHECK(neg);

    ga::Graph unreachable_cycle(3, true);
    unreachable_cycle.add_edge(1, 2, -1);
    unreachable_cycle.add_edge(2, 1, -1);
    auto sp2 = ga::bellman_ford(unreachable_cycle, 0, neg);
    CHECK(!neg);
    CHECK(!sp2.reachable(1));
}

static void test_topological_sort() {
    // Course prerequisites: 0 -> 2, 1 -> 2, 2 -> 3, 1 -> 4
    ga::Graph g(5, true);
    g.add_edge(0, 2);
    g.add_edge(1, 2);
    g.add_edge(2, 3);
    g.add_edge(1, 4);
    auto order = ga::topological_sort(g);
    CHECK(order.has_value());
    CHECK((*order == std::vector<int>{0, 1, 2, 3, 4}));
    CHECK(!ga::has_cycle(g));

    g.add_edge(3, 1);  // 1 -> 2 -> 3 -> 1
    CHECK(!ga::topological_sort(g).has_value());
    CHECK(ga::has_cycle(g));

    ga::Graph self_loop(1, true);
    self_loop.add_edge(0, 0);
    CHECK(ga::has_cycle(self_loop));

    ga::Graph undirected(2);
    CHECK(throws([&] { ga::topological_sort(undirected); }));
}

static bool is_cycle_in(const ga::Graph& g, const std::vector<int>& c) {
    if (c.empty()) return false;
    for (std::size_t i = 0; i < c.size(); ++i) {
        int u = c[i], v = c[(i + 1) % c.size()];
        bool found = false;
        for (const auto& e : g.neighbors(u)) found = found || e.to == v;
        if (!found) return false;
    }
    std::vector<int> sorted = c;
    std::sort(sorted.begin(), sorted.end());
    return std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end();
}

static void test_find_directed_cycle() {
    ga::Graph dag(5, true);
    dag.add_edge(0, 2);
    dag.add_edge(1, 2);
    dag.add_edge(2, 3);
    dag.add_edge(1, 4);
    CHECK(!ga::find_directed_cycle(dag).has_value());

    dag.add_edge(3, 1);  // 1 -> 2 -> 3 -> 1
    auto c = ga::find_directed_cycle(dag);
    CHECK(c.has_value() && is_cycle_in(dag, *c));
    CHECK(c && (*c == std::vector<int>{2, 3, 1}));

    ga::Graph self_loop(3, true);
    self_loop.add_edge(0, 1);
    self_loop.add_edge(2, 2);
    auto s = ga::find_directed_cycle(self_loop);
    CHECK(s && (*s == std::vector<int>{2}));

    // Cross edge into a finished subtree is not a cycle.
    ga::Graph diamond(4, true);
    diamond.add_edge(0, 1);
    diamond.add_edge(0, 2);
    diamond.add_edge(1, 3);
    diamond.add_edge(2, 3);
    CHECK(!ga::find_directed_cycle(diamond).has_value());

    // Agrees with has_cycle on a longer ring with a tail.
    ga::Graph ring(7, true);
    for (int i = 1; i < 6; ++i) ring.add_edge(i, i + 1);
    ring.add_edge(6, 2);
    ring.add_edge(0, 1);
    auto r = ga::find_directed_cycle(ring);
    CHECK(ga::has_cycle(ring) && r && r->size() == 5 && is_cycle_in(ring, *r));

    ga::Graph undirected(2);
    CHECK(throws([&] { ga::find_directed_cycle(undirected); }));
}

static void test_topological_levels() {
    // Course prerequisites: 0 -> 2, 1 -> 2, 2 -> 3, 1 -> 4
    ga::Graph g(5, true);
    g.add_edge(0, 2);
    g.add_edge(1, 2);
    g.add_edge(2, 3);
    g.add_edge(1, 4);
    auto levels = ga::topological_levels(g);
    CHECK(levels.has_value());
    CHECK((*levels == std::vector<std::vector<int>>{{0, 1}, {2, 4}, {3}}));

    // A vertex waits for its slowest predecessor: 0 -> 1 -> 2 and 0 -> 2.
    ga::Graph chain(3, true);
    chain.add_edge(0, 2);
    chain.add_edge(0, 1);
    chain.add_edge(1, 2);
    CHECK((*ga::topological_levels(chain) == std::vector<std::vector<int>>{{0}, {1}, {2}}));

    // Parallel edges and isolated vertices.
    ga::Graph multi(4, true);
    multi.add_edge(3, 0);
    multi.add_edge(3, 0);
    CHECK((*ga::topological_levels(multi) == std::vector<std::vector<int>>{{1, 2, 3}, {0}}));

    g.add_edge(3, 1);  // cycle 1 -> 2 -> 3 -> 1
    CHECK(!ga::topological_levels(g).has_value());
    CHECK(ga::topological_levels(ga::Graph(0, true))->empty());
    ga::Graph undirected(2);
    CHECK(throws([&] { ga::topological_levels(undirected); }));
}

static void test_disjoint_set() {
    ga::DisjointSet d(5);
    CHECK(d.set_count() == 5);
    CHECK(d.unite(0, 1));
    CHECK(d.unite(1, 2));
    CHECK(!d.unite(0, 2));
    CHECK(d.same(0, 2));
    CHECK(!d.same(0, 3));
    CHECK(d.set_size(2) == 3);
    CHECK(d.set_count() == 3);
}

static void test_kruskal() {
    ga::Graph g(4);
    g.add_edge(0, 1, 1);
    g.add_edge(1, 2, 2);
    g.add_edge(0, 2, 3);
    g.add_edge(2, 3, 4);
    g.add_edge(1, 3, 5);
    auto f = ga::kruskal(g);
    CHECK(f.total_weight == 7);
    CHECK(f.edges.size() == 3);
    CHECK(f.components == 1);

    ga::Graph forest(5);
    forest.add_edge(0, 1, 2);
    forest.add_edge(3, 4, 1);
    auto f2 = ga::kruskal(forest);
    CHECK(f2.total_weight == 3);
    CHECK(f2.components == 3);  // {0,1}, {2}, {3,4}

    ga::Graph directed(2, true);
    CHECK(throws([&] { ga::kruskal(directed); }));
}

static void test_prim() {
    ga::Graph g(5);
    g.add_edge(0, 1, 2);
    g.add_edge(0, 3, 6);
    g.add_edge(1, 2, 3);
    g.add_edge(1, 3, 8);
    g.add_edge(1, 4, 5);
    g.add_edge(2, 4, 7);
    g.add_edge(3, 4, 9);
    auto f = ga::prim(g);
    CHECK(f.total_weight == 16);
    CHECK(f.edges.size() == 4);
    CHECK(f.components == 1);
    CHECK(f.total_weight == ga::kruskal(g).total_weight);

    ga::Graph forest(5);
    forest.add_edge(0, 1, 2);
    forest.add_edge(3, 4, 1);
    auto f2 = ga::prim(forest);
    CHECK(f2.total_weight == 3);
    CHECK(f2.components == 3);

    CHECK(ga::prim(ga::Graph(0)).components == 0);
    ga::Graph directed(2, true);
    CHECK(throws([&] { ga::prim(directed); }));
}

static void test_floyd_warshall() {
    ga::Graph g(4, true);
    g.add_edge(0, 1, 3);
    g.add_edge(0, 3, 7);
    g.add_edge(1, 0, 8);
    g.add_edge(1, 2, 2);
    g.add_edge(2, 0, 5);
    g.add_edge(2, 3, 1);
    g.add_edge(3, 0, 2);
    auto ap = ga::floyd_warshall(g);
    CHECK(!ap.has_negative_cycle);
    CHECK(ap.dist[0][3] == 6);
    CHECK(ap.dist[1][0] == 5);
    CHECK(ap.dist[3][2] == 7);
    CHECK((ap.path(0, 3) == std::vector<int>{0, 1, 2, 3}));
    CHECK((ap.path(2, 2) == std::vector<int>{2}));
    // agrees with Dijkstra from every source
    for (int s = 0; s < 4; ++s) CHECK(ga::dijkstra(g, s).dist == ap.dist[s]);

    ga::Graph split(3, true);
    split.add_edge(0, 1, -2);
    auto ap2 = ga::floyd_warshall(split);
    CHECK(ap2.dist[0][1] == -2);
    CHECK(ap2.dist[1][0] == ga::INF);
    CHECK(ap2.path(0, 2).empty());

    split.add_edge(1, 0, 1);  // cycle weight -1
    CHECK(ga::floyd_warshall(split).has_negative_cycle);
}

static void test_johnson() {
    // Same graph as the Floyd-Warshall test: results must match exactly.
    ga::Graph g(4, true);
    g.add_edge(0, 1, 3);
    g.add_edge(0, 3, 7);
    g.add_edge(1, 0, 8);
    g.add_edge(1, 2, 2);
    g.add_edge(2, 0, 5);
    g.add_edge(2, 3, 1);
    g.add_edge(3, 0, 2);
    auto jp = ga::johnson(g);
    auto fw = ga::floyd_warshall(g);
    CHECK(!jp.has_negative_cycle);
    CHECK(jp.dist == fw.dist);
    CHECK((jp.path(0, 3) == std::vector<int>{0, 1, 2, 3}));
    CHECK((jp.path(2, 2) == std::vector<int>{2}));

    // Negative edges without a negative cycle.
    ga::Graph neg(5, true);
    neg.add_edge(0, 1, 4);
    neg.add_edge(0, 2, 2);
    neg.add_edge(2, 1, -3);
    neg.add_edge(1, 3, 2);
    neg.add_edge(3, 4, -1);
    neg.add_edge(2, 4, 5);
    auto jn = ga::johnson(neg);
    auto fn = ga::floyd_warshall(neg);
    CHECK(!jn.has_negative_cycle);
    CHECK(jn.dist == fn.dist);
    CHECK(jn.dist[0][4] == 0);  // 0 -> 2 -> 1 -> 3 -> 4 = 2 - 3 + 2 - 1
    CHECK((jn.path(0, 4) == std::vector<int>{0, 2, 1, 3, 4}));
    CHECK(jn.dist[4][0] == ga::INF);
    CHECK(jn.path(4, 0).empty());
    // every reconstructed path has the reported length
    for (int u = 0; u < 5; ++u)
        for (int v = 0; v < 5; ++v) {
            auto p = jn.path(u, v);
            if (p.empty()) continue;
            long long len = 0;
            for (std::size_t i = 0; i + 1 < p.size(); ++i) {
                long long best = ga::INF;
                for (const auto& e : neg.neighbors(p[i]))
                    if (e.to == p[i + 1]) best = std::min(best, e.weight);
                len += best;
            }
            CHECK(len == jn.dist[u][v]);
        }

    // Negative cycle unreachable from 0 is still detected.
    ga::Graph cyc(4, true);
    cyc.add_edge(0, 1, 1);
    cyc.add_edge(2, 3, -2);
    cyc.add_edge(3, 2, 1);
    auto jc = ga::johnson(cyc);
    CHECK(jc.has_negative_cycle);
    CHECK(jc.path(0, 1).empty());

    CHECK(ga::johnson(ga::Graph(0, true)).dist.empty());
}

static void test_scc() {
    // {0,1,2} cycle -> {3,4} cycle -> 5
    ga::Graph g(6, true);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    g.add_edge(2, 0);
    g.add_edge(2, 3);
    g.add_edge(3, 4);
    g.add_edge(4, 3);
    g.add_edge(4, 5);
    auto r = ga::strongly_connected_components(g);
    CHECK(r.count == 3);
    CHECK(r.component[0] == r.component[2]);
    CHECK(r.component[3] == r.component[4]);
    CHECK(r.component[0] != r.component[3]);
    // sinks first: {5} before {3,4} before {0,1,2}
    CHECK(r.component[5] < r.component[3]);
    CHECK(r.component[3] < r.component[0]);
    auto groups = r.groups();
    CHECK((groups[r.component[1]] == std::vector<int>{0, 1, 2}));

    // a long path must not blow the stack and gives n singleton components
    const int n = 200000;
    ga::Graph path(n, true);
    for (int i = 0; i + 1 < n; ++i) path.add_edge(i, i + 1);
    CHECK(ga::strongly_connected_components(path).count == n);

    ga::Graph undirected(2);
    CHECK(throws([&] { ga::strongly_connected_components(undirected); }));
}

static void test_condensation() {
    ga::Graph g(6, true);
    g.add_edge(0, 1, 1);
    g.add_edge(1, 0, 1);
    g.add_edge(1, 2, 7);
    g.add_edge(0, 2, 4);  // parallel to 1 -> 2 after condensing
    g.add_edge(2, 3, 1);
    g.add_edge(3, 2, 1);
    g.add_edge(3, 4, 2);
    g.add_edge(5, 4, 1);
    auto scc = ga::strongly_connected_components(g);
    CHECK(scc.count == 4);
    auto dag = ga::condensation(g, scc);
    CHECK(dag.size() == 4);
    CHECK(dag.edge_count() == 3);
    CHECK(!ga::has_cycle(dag));
    int a = scc.component[0], b = scc.component[2];
    CHECK(dag.neighbors(a).size() == 1);
    CHECK(dag.neighbors(a)[0].to == b);
    CHECK(dag.neighbors(a)[0].weight == 4);
    CHECK(dag.neighbors(scc.component[4]).empty());
}

static void test_cut_structure() {
    // triangle 0-1-2, bridge 1-3, then path 3-4-5
    ga::Graph g(6);
    g.add_edge(0, 1);
    g.add_edge(1, 2);
    g.add_edge(2, 0);
    g.add_edge(1, 3);
    g.add_edge(3, 4);
    g.add_edge(4, 5);
    auto r = ga::find_cut_structure(g);
    CHECK((r.bridges == std::vector<std::pair<int, int>>{{1, 3}, {3, 4}, {4, 5}}));
    CHECK((r.articulation_points == std::vector<int>{1, 3, 4}));

    ga::Graph cycle(4);
    for (int i = 0; i < 4; ++i) cycle.add_edge(i, (i + 1) % 4);
    auto rc = ga::find_cut_structure(cycle);
    CHECK(rc.bridges.empty());
    CHECK(rc.articulation_points.empty());

    ga::Graph doubled(2);
    doubled.add_edge(0, 1);
    doubled.add_edge(0, 1);
    CHECK(ga::find_cut_structure(doubled).bridges.empty());

    ga::Graph star(4);  // centre 0 is a cut vertex as DFS root
    star.add_edge(0, 1);
    star.add_edge(0, 2);
    star.add_edge(0, 3);
    CHECK((ga::find_cut_structure(star).articulation_points == std::vector<int>{0}));

    ga::Graph directed(2, true);
    CHECK(throws([&] { ga::find_cut_structure(directed); }));
}

static void test_bipartite() {
    ga::Graph square(5);  // 4-cycle plus an isolated vertex
    for (int i = 0; i < 4; ++i) square.add_edge(i, (i + 1) % 4);
    std::vector<int> side;
    CHECK(ga::is_bipartite(square, side));
    CHECK(side.size() == 5);
    for (int u = 0; u < 4; ++u)
        for (const auto& e : square.neighbors(u)) CHECK(side[u] != side[e.to]);

    ga::Graph triangle(3);
    triangle.add_edge(0, 1);
    triangle.add_edge(1, 2);
    triangle.add_edge(2, 0);
    CHECK(!ga::is_bipartite(triangle, side));
    CHECK(side.empty());

    ga::Graph loop(1);
    loop.add_edge(0, 0);
    CHECK(!ga::is_bipartite(loop, side));

    ga::Graph directed(2, true);
    CHECK(throws([&] { ga::is_bipartite(directed, side); }));
}

static void test_zero_one_bfs() {
    ga::Graph g(5, true);
    g.add_edge(0, 1, 1);
    g.add_edge(0, 2, 0);
    g.add_edge(2, 1, 0);
    g.add_edge(1, 3, 1);
    g.add_edge(2, 3, 1);
    auto sp = ga::zero_one_bfs(g, 0);
    CHECK(sp.dist[1] == 0);
    CHECK(sp.dist[3] == 1);
    CHECK(!sp.reachable(4));
    CHECK((sp.path_to(1) == std::vector<int>{0, 2, 1}));

    // agrees with dijkstra on a random 0/1-weighted graph
    ga::Graph r(30, true);
    unsigned seed = 12345;
    for (int i = 0; i < 120; ++i) {
        seed = seed * 1103515245u + 12345u;
        int u = (seed >> 8) % 30;
        seed = seed * 1103515245u + 12345u;
        int v = (seed >> 8) % 30;
        r.add_edge(u, v, (seed >> 20) & 1);
    }
    CHECK(ga::zero_one_bfs(r, 0).dist == ga::dijkstra(r, 0).dist);

    ga::Graph bad(2, true);
    bad.add_edge(0, 1, 2);
    CHECK(throws([&] { ga::zero_one_bfs(bad, 0); }));
}

static void test_max_flow() {
    // CLRS example network, max flow 23
    ga::MaxFlow f(6);
    f.add_edge(0, 1, 16);
    f.add_edge(0, 2, 13);
    f.add_edge(1, 2, 10);
    f.add_edge(2, 1, 4);
    f.add_edge(1, 3, 12);
    int e32 = f.add_edge(3, 2, 9);
    f.add_edge(2, 4, 14);
    f.add_edge(4, 3, 7);
    int e35 = f.add_edge(3, 5, 20);
    int e45 = f.add_edge(4, 5, 4);
    CHECK(f.run(0, 5) == 23);
    CHECK(f.flow_on(e35) + f.flow_on(e45) == 23);
    CHECK(f.flow_on(e32) >= 0 && f.flow_on(e32) <= 9);
    CHECK(f.run(0, 5) == 0);  // already saturated

    auto side = f.min_cut_side(0);
    CHECK(side[0] && !side[5]);

    // bipartite matching: 3 workers, 3 jobs, perfect matching exists
    ga::MaxFlow m(8);  // 0 = source, 1..3 workers, 4..6 jobs, 7 = sink
    for (int w = 1; w <= 3; ++w) m.add_edge(0, w, 1);
    for (int j = 4; j <= 6; ++j) m.add_edge(j, 7, 1);
    m.add_edge(1, 4, 1);
    m.add_edge(1, 5, 1);
    m.add_edge(2, 4, 1);
    m.add_edge(3, 6, 1);
    CHECK(m.run(0, 7) == 3);

    ga::Graph g(3, true);
    g.add_edge(0, 1, 5);
    g.add_edge(1, 2, 3);
    g.add_edge(1, 1, 7);  // self-loop carries no s-t flow
    CHECK(ga::MaxFlow::from_graph(g).run(0, 2) == 3);
    CHECK(throws([] { ga::MaxFlow::from_graph(ga::Graph(2)); }));
    CHECK(throws([&] { f.run(1, 1); }));
    CHECK(throws([&] { f.add_edge(0, 1, -1); }));
}

static void test_lca() {
    // Tree: 0-1, 0-2, 1-3, 1-4, 2-5, 4-6 (rooted at 0); 7 is isolated.
    ga::Graph g(8);
    g.add_edge(0, 1);
    g.add_edge(0, 2);
    g.add_edge(1, 3);
    g.add_edge(1, 4);
    g.add_edge(2, 5);
    g.add_edge(4, 6);
    ga::LCA lca(g);  // vertex 7 is its own tree
    CHECK(lca.query(3, 6) == 1);
    CHECK(lca.query(6, 5) == 0);
    CHECK(lca.query(4, 6) == 4);
    CHECK(lca.query(2, 2) == 2);
    CHECK(lca.query(3, 7) == -1);
    CHECK(lca.depth(6) == 3);
    CHECK(lca.parent(0) == -1);
    CHECK(lca.ancestor(6, 2) == 1);
    CHECK(lca.ancestor(6, 4) == -1);
    CHECK(lca.distance(3, 5) == 4);
    CHECK(lca.distance(7, 0) == -1);

    ga::LCA rerooted(g, 4);
    CHECK(rerooted.query(3, 6) == 4);
    CHECK(rerooted.query(5, 3) == 1);

    // long path: deep iterative build and many lifting levels
    const int n = 100000;
    ga::Graph path(n);
    for (int i = 0; i + 1 < n; ++i) path.add_edge(i, i + 1);
    ga::LCA pl(path);
    CHECK(pl.query(n - 1, 12345) == 12345);
    CHECK(pl.ancestor(n - 1, n - 1) == 0);

    ga::Graph cyc(3);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 2);
    cyc.add_edge(2, 0);
    CHECK(throws([&] { ga::LCA bad(cyc); }));
    ga::Graph two_cycles(5);  // 4 edges on 5 vertices but not a forest
    two_cycles.add_edge(0, 1);
    two_cycles.add_edge(1, 2);
    two_cycles.add_edge(2, 0);
    two_cycles.add_edge(3, 3);
    CHECK(throws([&] { ga::LCA bad(two_cycles); }));
    ga::Graph parallel(3);  // duplicate edge is a 2-cycle
    parallel.add_edge(0, 1);
    parallel.add_edge(0, 1);
    CHECK(throws([&] { ga::LCA bad(parallel); }));
    CHECK(throws([] { ga::LCA bad(ga::Graph(2, true)); }));
}

// Checks that walk is a valid Eulerian path of g: consecutive vertices are
// joined by an unused edge and every edge is used exactly once.
static bool is_euler_walk(const ga::Graph& g, const std::vector<int>& walk) {
    std::vector<std::vector<int>> left(g.size(), std::vector<int>(g.size(), 0));
    for (int u = 0; u < g.size(); ++u)
        for (const auto& e : g.neighbors(u)) ++left[u][e.to];
    for (std::size_t i = 0; i + 1 < walk.size(); ++i) {
        int u = walk[i], v = walk[i + 1];
        if (left[u][v] == 0) return false;
        --left[u][v];
        if (!g.directed() && u != v) --left[v][u];
    }
    for (auto& row : left)
        for (int c : row)
            if (c != 0) return false;
    return walk.size() == g.edge_count() + 1;
}

static void test_eulerian_path() {
    ga::Graph tri(3);  // undirected triangle: circuit from 0
    tri.add_edge(0, 1);
    tri.add_edge(1, 2);
    tri.add_edge(2, 0);
    auto c = ga::eulerian_path(tri);
    CHECK(c && is_euler_walk(tri, *c) && c->front() == 0 && c->back() == 0);

    ga::Graph house(5);  // two odd vertices: path must run 0 -> ... -> 1
    house.add_edge(0, 1);
    house.add_edge(0, 2);
    house.add_edge(1, 2);
    house.add_edge(1, 3);
    house.add_edge(2, 3);
    house.add_edge(2, 4);
    house.add_edge(3, 4);
    house.add_edge(0, 3);
    auto h = ga::eulerian_path(house);
    CHECK(h && is_euler_walk(house, *h) && h->front() == 0 && h->back() == 1);

    ga::Graph star(4);  // four odd vertices
    star.add_edge(0, 1);
    star.add_edge(0, 2);
    star.add_edge(0, 3);
    CHECK(!ga::eulerian_path(star));

    ga::Graph d(4, true);  // directed path with a loop and parallel edges
    d.add_edge(3, 0);
    d.add_edge(0, 1);
    d.add_edge(1, 1);
    d.add_edge(1, 2);
    d.add_edge(2, 1);
    d.add_edge(1, 2);
    auto dp = ga::eulerian_path(d);
    CHECK(dp && is_euler_walk(d, *dp) && dp->front() == 3 && dp->back() == 2);

    ga::Graph unbalanced(3, true);
    unbalanced.add_edge(0, 1);
    unbalanced.add_edge(0, 2);
    CHECK(!ga::eulerian_path(unbalanced));

    ga::Graph split(4);  // two separate cycles: degrees fine, not connected
    split.add_edge(0, 1);
    split.add_edge(0, 1);
    split.add_edge(2, 3);
    split.add_edge(2, 3);
    CHECK(!ga::eulerian_path(split));

    ga::Graph loops(2);
    loops.add_edge(1, 1);
    auto l = ga::eulerian_path(loops);
    CHECK(l && *l == std::vector<int>({1, 1}));

    CHECK(*ga::eulerian_path(ga::Graph(3)) == std::vector<int>({0}));
    CHECK(ga::eulerian_path(ga::Graph(0))->empty());
}

static void test_longest_path_dag() {
    // Task graph: 0 -> 1 (3), 0 -> 2 (2), 1 -> 3 (4), 2 -> 3 (6), 3 -> 4 (1)
    ga::Graph g(5, true);
    g.add_edge(0, 1, 3);
    g.add_edge(0, 2, 2);
    g.add_edge(1, 3, 4);
    g.add_edge(2, 3, 6);
    g.add_edge(3, 4, 1);
    auto p = ga::longest_path_dag(g);
    CHECK(p && p->length == 9);
    CHECK(p && p->vertices == std::vector<int>({0, 2, 3, 4}));

    // Negative edges: never worth taking, so the best path is a single vertex.
    ga::Graph neg(3, true);
    neg.add_edge(0, 1, -5);
    neg.add_edge(1, 2, -1);
    auto q = ga::longest_path_dag(neg);
    CHECK(q && q->length == 0 && q->vertices.size() == 1);

    // Path may start mid-graph: 0 -(-10)-> 1 -(7)-> 2
    ga::Graph mid(3, true);
    mid.add_edge(0, 1, -10);
    mid.add_edge(1, 2, 7);
    auto r = ga::longest_path_dag(mid);
    CHECK(r && r->length == 7 && r->vertices == std::vector<int>({1, 2}));

    ga::Graph cyc(2, true);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 0);
    CHECK(!ga::longest_path_dag(cyc));
    CHECK(ga::longest_path_dag(ga::Graph(0, true))->vertices.empty());
    CHECK(throws([] { ga::longest_path_dag(ga::Graph(2)); }));
}

static bool valid_matching(const ga::BipartiteMatching& m,
                           const std::vector<std::vector<int>>& adj) {
    int count = 0;
    for (int u = 0; u < static_cast<int>(m.match_left.size()); ++u) {
        int v = m.match_left[u];
        if (v == -1) continue;
        ++count;
        if (m.match_right[v] != u) return false;
        bool edge = false;
        for (int x : adj[u]) edge |= x == v;
        if (!edge) return false;
    }
    for (int v = 0; v < static_cast<int>(m.match_right.size()); ++v)
        if (m.match_right[v] != -1 && m.match_left[m.match_right[v]] != v) return false;
    return count == m.size;
}

static void test_hopcroft_karp() {
    // Greedy pairing 0-0 blocks 1; an augmenting path fixes it.
    std::vector<std::vector<int>> adj{{0, 1}, {0}, {1, 2}};
    auto m = ga::hopcroft_karp(3, 3, adj);
    CHECK(m.size == 3);
    CHECK(valid_matching(m, adj));
    CHECK(m.match_left[1] == 0 && m.match_left[0] == 1 && m.match_left[2] == 2);

    // Two left vertices compete for one right vertex.
    std::vector<std::vector<int>> star{{0}, {0}, {0, 0}};
    auto s = ga::hopcroft_karp(3, 1, star);
    CHECK(s.size == 1 && valid_matching(s, star));

    // Empty and edgeless graphs.
    CHECK(ga::hopcroft_karp(0, 0, {}).size == 0);
    std::vector<std::vector<int>> none(4);
    auto n = ga::hopcroft_karp(4, 2, none);
    CHECK(n.size == 0 && n.match_right == std::vector<int>(2, -1));

    // Long alternating chain: left i -> {i, i+1}, built so the first phase's
    // greedy choices must be undone along a path of length ~2k.
    const int k = 2000;
    std::vector<std::vector<int>> chain(k);
    for (int i = 0; i < k; ++i) {
        if (i + 1 < k) chain[i].push_back(i + 1);
        chain[i].push_back(i);
    }
    chain[k - 1] = {k - 1, 0};
    auto c = ga::hopcroft_karp(k, k, chain);
    CHECK(c.size == k && valid_matching(c, chain));

    // Agrees with MaxFlow on a random-ish bipartite graph.
    const int L = 40, R = 35;
    std::vector<std::vector<int>> g(L);
    unsigned seed = 12345;
    for (int u = 0; u < L; ++u)
        for (int v = 0; v < R; ++v) {
            seed = seed * 1103515245u + 12345u;
            if ((seed >> 16) % 10 == 0) g[u].push_back(v);
        }
    ga::MaxFlow f(L + R + 2);
    const int src = L + R, sink = L + R + 1;
    for (int u = 0; u < L; ++u) {
        f.add_edge(src, u, 1);
        for (int v : g[u]) f.add_edge(u, L + v, 1);
    }
    for (int v = 0; v < R; ++v) f.add_edge(L + v, sink, 1);
    auto hk = ga::hopcroft_karp(L, R, g);
    CHECK(hk.size == f.run(src, sink));
    CHECK(valid_matching(hk, g));

    CHECK(throws([] { ga::hopcroft_karp(1, 1, {{1}}); }));
    CHECK(throws([] { ga::hopcroft_karp(2, 1, {{0}}); }));
}

static void test_astar() {
    // 6x6 grid, 4-neighbour moves of cost 1, with a wall in column 2 that
    // has a gap only in the bottom row.
    const int W = 6, H = 6;
    auto id = [&](int r, int c) { return r * W + c; };
    auto wall = [](int r, int c) { return c == 2 && r != 5; };
    ga::Graph g(W * H);
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            if (wall(r, c)) continue;
            if (c + 1 < W && !wall(r, c + 1)) g.add_edge(id(r, c), id(r, c + 1));
            if (r + 1 < H && !wall(r + 1, c)) g.add_edge(id(r, c), id(r + 1, c));
        }
    const int src = id(0, 0), dst = id(0, 5);
    auto manhattan = [&](int v) { return std::abs(v / W - 0) + std::abs(v % W - 5); };
    auto res = ga::astar(g, src, dst, manhattan);
    auto dj = ga::dijkstra(g, src);
    CHECK(res.has_value());
    CHECK(res && res->cost == dj.dist[dst] && res->cost == 15);
    CHECK(res && res->path.front() == src && res->path.back() == dst);
    CHECK(res && res->path.size() == 16);
    auto blind = ga::astar(g, src, dst, [](int) { return 0; });
    CHECK(blind && blind->cost == 15);
    CHECK(res && blind && res->expanded <= blind->expanded);  // heuristic prunes

    // Weighted directed graph: cheaper detour beats the direct edge.
    ga::Graph d(4, true);
    d.add_edge(0, 3, 10);
    d.add_edge(0, 1, 2);
    d.add_edge(1, 2, 2);
    d.add_edge(2, 3, 2);
    auto r2 = ga::astar(d, 0, 3, [](int) { return 0; });
    CHECK(r2 && r2->cost == 6 && (r2->path == std::vector<int>{0, 1, 2, 3}));
    CHECK(!ga::astar(d, 3, 0, [](int) { return 0; }).has_value());  // unreachable
    auto self = ga::astar(d, 2, 2, [](int) { return 0; });
    CHECK(self && self->cost == 0 && self->path.size() == 1);
    CHECK(throws([&] { ga::astar(d, 0, 9, [](int) { return 0; }); }));

    ga::Graph neg(2, true);
    neg.add_edge(0, 1, -1);
    CHECK(throws([&] { ga::astar(neg, 0, 1, [](int) { return 0; }); }));
}

static void test_core_decomposition() {
    using namespace ga;
    // A 4-clique {0,1,2,3}, a triangle-free tail 3-4-5, and an isolated 6.
    Graph g(7);
    for (int i = 0; i < 4; ++i)
        for (int j = i + 1; j < 4; ++j) g.add_edge(i, j);
    g.add_edge(3, 4);
    g.add_edge(4, 5);
    CoreDecomposition cd = core_decomposition(g);
    CHECK((cd.core == std::vector<int>{3, 3, 3, 3, 1, 1, 0}));
    CHECK(cd.degeneracy == 3);
    CHECK(cd.order.size() == 7);
    CHECK(cd.order.front() == 6);  // degree 0 is peeled first
    CHECK((k_core(g, 3) == std::vector<int>{0, 1, 2, 3}));
    CHECK((k_core(g, 1) == std::vector<int>{0, 1, 2, 3, 4, 5}));
    CHECK(k_core(g, 4).empty());

    // A cycle is a 2-core; a self-loop does not raise a vertex's core.
    Graph c(4);
    for (int i = 0; i < 4; ++i) c.add_edge(i, (i + 1) % 4);
    c.add_edge(0, 0);
    CHECK((core_decomposition(c).core == std::vector<int>{2, 2, 2, 2}));

    Graph empty(0);
    CHECK(core_decomposition(empty).degeneracy == 0);

    bool threw = false;
    try {
        core_decomposition(Graph(2, true));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void test_count_paths_dag() {
    // 0 -> 1 -> 3, 0 -> 2 -> 3, 0 -> 3, plus a parallel 1 -> 3 and an
    // unreachable vertex 4 feeding into 3.
    ga::Graph g(5, true);
    g.add_edge(0, 1);
    g.add_edge(0, 2);
    g.add_edge(1, 3);
    g.add_edge(1, 3);
    g.add_edge(2, 3);
    g.add_edge(0, 3);
    g.add_edge(4, 3);
    auto ways = ga::count_paths_dag(g, 0);
    CHECK(ways.has_value());
    CHECK((*ways == std::vector<unsigned long long>{1, 1, 1, 4, 0}));
    CHECK((*ga::count_paths_dag(g, 4) == std::vector<unsigned long long>{0, 0, 0, 1, 1}));

    // A ladder of 40 diamonds has 2^40 source-to-sink paths.
    ga::Graph ladder(81, true);
    for (int i = 0; i < 40; ++i) {
        ladder.add_edge(2 * i, 2 * i + 1);
        ladder.add_edge(2 * i, 2 * i + 2);
        ladder.add_edge(2 * i + 1, 2 * i + 2);
    }
    CHECK((*ga::count_paths_dag(ladder, 0))[80] == (1ULL << 40));

    ga::Graph cyc(2, true);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 0);
    CHECK(!ga::count_paths_dag(cyc, 0).has_value());
    CHECK(throws([&] { ga::count_paths_dag(g, 5); }));
    CHECK(throws([] { ga::count_paths_dag(ga::Graph(2), 0); }));
}

static bool is_odd_cycle_in(const ga::Graph& g, const std::vector<int>& c) {
    if (c.empty() || c.size() % 2 == 0) return false;
    std::vector<int> sorted = c;
    std::sort(sorted.begin(), sorted.end());
    if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) return false;
    for (std::size_t i = 0; i < c.size(); ++i) {
        int u = c[i], v = c[(i + 1) % c.size()];
        bool found = false;
        for (const auto& e : g.neighbors(u)) found = found || e.to == v;
        if (!found) return false;
    }
    return true;
}

static void test_find_odd_cycle() {
    // Even cycle and a tree: bipartite, no witness.
    ga::Graph c4(4);
    for (int i = 0; i < 4; ++i) c4.add_edge(i, (i + 1) % 4);
    CHECK(!ga::find_odd_cycle(c4).has_value());
    CHECK(!ga::find_odd_cycle(ga::Graph(0)).has_value());

    // Parallel edges form an even (length-2) cycle, still bipartite.
    ga::Graph multi(2);
    multi.add_edge(0, 1);
    multi.add_edge(0, 1);
    CHECK(!ga::find_odd_cycle(multi).has_value());

    ga::Graph tri(3);
    tri.add_edge(0, 1);
    tri.add_edge(1, 2);
    tri.add_edge(2, 0);
    auto t = ga::find_odd_cycle(tri);
    CHECK(t && t->size() == 3 && is_odd_cycle_in(tri, *t));

    ga::Graph loop(3);
    loop.add_edge(0, 1);
    loop.add_edge(2, 2);
    auto l = ga::find_odd_cycle(loop);
    CHECK(l && (*l == std::vector<int>{2}));

    // Pentagon reached through a tail in a second component.
    ga::Graph g(8);
    g.add_edge(0, 1);
    g.add_edge(2, 3);
    for (int i = 0; i < 5; ++i) g.add_edge(3 + i, 3 + (i + 1) % 5);
    auto p = ga::find_odd_cycle(g);
    CHECK(p && p->size() == 5 && is_odd_cycle_in(g, *p));

    // Petersen graph is not bipartite; agrees with is_bipartite.
    ga::Graph pet(10);
    for (int i = 0; i < 5; ++i) {
        pet.add_edge(i, (i + 1) % 5);
        pet.add_edge(i, i + 5);
        pet.add_edge(i + 5, (i + 2) % 5 + 5);
    }
    std::vector<int> side;
    auto w = ga::find_odd_cycle(pet);
    CHECK(!ga::is_bipartite(pet, side) && w && is_odd_cycle_in(pet, *w));

    ga::Graph directed(2, true);
    CHECK(throws([&] { ga::find_odd_cycle(directed); }));
}

static void test_girth() {
    ga::Graph tree(5);
    tree.add_edge(0, 1);
    tree.add_edge(1, 2);
    tree.add_edge(1, 3);
    CHECK(ga::girth(tree) == -1);
    CHECK(ga::girth(ga::Graph(0)) == -1);

    // Square 0-1-2-3 with a pendant triangle 3-4-5 hanging off it.
    ga::Graph g(6);
    for (int i = 0; i < 4; ++i) g.add_edge(i, (i + 1) % 4);
    CHECK(ga::girth(g) == 4);
    g.add_edge(3, 4);
    g.add_edge(4, 5);
    g.add_edge(5, 3);
    CHECK(ga::girth(g) == 3);

    // Odd cycle only: pentagon.
    ga::Graph c5(5);
    for (int i = 0; i < 5; ++i) c5.add_edge(i, (i + 1) % 5);
    CHECK(ga::girth(c5) == 5);

    // Petersen graph has girth 5.
    ga::Graph pet(10);
    for (int i = 0; i < 5; ++i) {
        pet.add_edge(i, (i + 1) % 5);
        pet.add_edge(i, i + 5);
        pet.add_edge(i + 5, (i + 2) % 5 + 5);
    }
    CHECK(ga::girth(pet) == 5);

    ga::Graph multi(3);
    multi.add_edge(0, 1);
    multi.add_edge(1, 0);
    CHECK(ga::girth(multi) == 2);
    multi.add_edge(2, 2);
    CHECK(ga::girth(multi) == 1);

    CHECK(throws([] { ga::girth(ga::Graph(2, true)); }));
}

static void test_tree_diameter_and_centers() {
    // Edges: 0-1, 0-2, 0-3, 1-4, 3-5 (weight 1) and 5-6 (weight 10).
    ga::Graph t(7);
    t.add_edge(0, 1);
    t.add_edge(0, 2);
    t.add_edge(0, 3);
    t.add_edge(1, 4);
    t.add_edge(3, 5);
    t.add_edge(5, 6, 10);
    ga::TreeDiameter d = ga::tree_diameter(t);
    CHECK(d.length == 14);
    CHECK(d.vertices.size() == 6);
    std::vector<int> ends{d.vertices.front(), d.vertices.back()};
    std::sort(ends.begin(), ends.end());
    CHECK((ends == std::vector<int>{4, 6}));
    // Hop-count centers ignore weights: path 4-1-0-3-5-6 has 5 edges.
    CHECK((ga::tree_centers(t) == std::vector<int>{0, 3}));

    ga::Graph path(5);
    for (int i = 0; i < 4; ++i) path.add_edge(i, i + 1);
    CHECK((ga::tree_centers(path) == std::vector<int>{2}));
    CHECK(ga::tree_diameter(path).length == 4);

    ga::Graph single(1);
    CHECK(ga::tree_diameter(single).length == 0);
    CHECK((ga::tree_diameter(single).vertices == std::vector<int>{0}));
    CHECK((ga::tree_centers(single) == std::vector<int>{0}));

    ga::Graph pair(2);
    pair.add_edge(1, 0, 3);
    CHECK(ga::tree_diameter(pair).length == 3);
    CHECK((ga::tree_centers(pair) == std::vector<int>{0, 1}));

    ga::Graph forest(4);
    forest.add_edge(0, 1);
    forest.add_edge(2, 3);
    forest.add_edge(0, 1);  // right edge count, but disconnected
    CHECK(throws([&] { ga::tree_centers(forest); }));
    ga::Graph cyc(3);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 2);
    cyc.add_edge(2, 0);
    CHECK(throws([&] { ga::tree_diameter(cyc); }));
    ga::Graph neg(2);
    neg.add_edge(0, 1, -1);
    CHECK(throws([&] { ga::tree_diameter(neg); }));
    CHECK(throws([] { ga::tree_centers(ga::Graph(0)); }));
    CHECK(throws([] { ga::tree_centers(ga::Graph(1, true)); }));
}

static void test_subtree_sizes() {
    // Edges: 0-1, 0-2, 0-3, 1-4, 3-5, 5-6.
    ga::Graph t(7);
    t.add_edge(0, 1);
    t.add_edge(0, 2);
    t.add_edge(0, 3);
    t.add_edge(1, 4);
    t.add_edge(3, 5);
    t.add_edge(5, 6, 10);  // weights do not matter
    CHECK((ga::subtree_sizes(t) == std::vector<int>{7, 2, 1, 3, 1, 2, 1}));
    // Re-rooting at 5: its subtree is everything, 3 now holds 0's side.
    CHECK((ga::subtree_sizes(t, 5) == std::vector<int>{4, 2, 1, 5, 1, 7, 1}));

    // On a path rooted at one end, sizes count down.
    ga::Graph path(5);
    for (int i = 0; i < 4; ++i) path.add_edge(i, i + 1);
    CHECK((ga::subtree_sizes(path) == std::vector<int>{5, 4, 3, 2, 1}));
    CHECK((ga::subtree_sizes(path, 4) == std::vector<int>{1, 2, 3, 4, 5}));

    CHECK((ga::subtree_sizes(ga::Graph(1)) == std::vector<int>{1}));
    CHECK(throws([&] { ga::subtree_sizes(path, 5); }));
    CHECK(throws([] { ga::subtree_sizes(ga::Graph(0)); }));
    ga::Graph cyc(3);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 2);
    cyc.add_edge(2, 0);
    CHECK(throws([&] { ga::subtree_sizes(cyc); }));
}

static void test_tree_centroids() {
    // Star: the hub is the only centroid.
    ga::Graph star(5);
    for (int i = 1; i < 5; ++i) star.add_edge(0, i);
    CHECK((ga::tree_centroids(star) == std::vector<int>{0}));

    // Even path: the two middle vertices split it 3 / 3.
    ga::Graph path(6);
    for (int i = 0; i < 5; ++i) path.add_edge(i, i + 1);
    CHECK((ga::tree_centroids(path) == std::vector<int>{2, 3}));

    // Centroid differs from the hop-count center: a long tail on one side
    // pulls the center away, while a bushy side keeps the centroid.
    // 0 has leaves 1..4; 0-5-6-7-8-9 is a tail.
    ga::Graph t(10);
    for (int i = 1; i < 5; ++i) t.add_edge(0, i);
    t.add_edge(0, 5);
    for (int i = 5; i < 9; ++i) t.add_edge(i, i + 1);
    CHECK((ga::tree_centroids(t) == std::vector<int>{0, 5}));
    CHECK((ga::tree_centers(t) == std::vector<int>{6}));

    // Every centroid leaves components of at most n / 2 vertices.
    for (int c : ga::tree_centroids(t)) {
        std::vector<int> s = ga::subtree_sizes(t, c);
        for (const auto& e : t.neighbors(c)) CHECK(2 * s[e.to] <= t.size());
    }

    CHECK((ga::tree_centroids(ga::Graph(1)) == std::vector<int>{0}));
    ga::Graph pair(2);
    pair.add_edge(0, 1);
    CHECK((ga::tree_centroids(pair) == std::vector<int>{0, 1}));
    CHECK(throws([] { ga::tree_centroids(ga::Graph(3)); }));
}

static void test_dsatur_coloring() {
    // Even cycle: 2 colours; odd cycle: 3.
    ga::Graph c6(6), c7(7);
    for (int i = 0; i < 6; ++i) c6.add_edge(i, (i + 1) % 6);
    for (int i = 0; i < 7; ++i) c7.add_edge(i, (i + 1) % 7);
    ga::Coloring a = ga::dsatur_coloring(c6);
    CHECK(a.count == 2);
    CHECK(ga::is_proper_coloring(c6, a.color));
    ga::Coloring b = ga::dsatur_coloring(c7);
    CHECK(b.count == 3);
    CHECK(ga::is_proper_coloring(c7, b.color));

    // K5 needs 5 colours; a wheel with an odd rim (hub + 5-cycle) needs 4.
    ga::Graph k5(5);
    for (int i = 0; i < 5; ++i)
        for (int j = i + 1; j < 5; ++j) k5.add_edge(i, j);
    CHECK(ga::dsatur_coloring(k5).count == 5);
    ga::Graph wheel(6);
    for (int i = 0; i < 5; ++i) {
        wheel.add_edge(5, i);
        wheel.add_edge(i, (i + 1) % 5);
    }
    ga::Coloring w = ga::dsatur_coloring(wheel);
    CHECK(w.count == 4);
    CHECK(ga::is_proper_coloring(wheel, w.color));

    // Crown graph (K4,4 minus a perfect matching) fools plain greedy in id
    // order into using 4 colours; DSatur finds the bipartition.
    ga::Graph crown(8);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if (i != j) crown.add_edge(2 * i, 2 * j + 1);
    ga::Coloring cr = ga::dsatur_coloring(crown);
    CHECK(cr.count == 2);
    CHECK(ga::is_proper_coloring(crown, cr.color));

    // Isolated vertices and the empty graph.
    CHECK(ga::dsatur_coloring(ga::Graph(3)).count == 1);
    CHECK(ga::dsatur_coloring(ga::Graph(0)).count == 0);

    CHECK(!ga::is_proper_coloring(c6, std::vector<int>(6, 0)));
    CHECK(!ga::is_proper_coloring(c6, std::vector<int>{0, 1}));
    ga::Graph loop(2);
    loop.add_edge(1, 1);
    CHECK(throws([&] { ga::dsatur_coloring(loop); }));
    CHECK(throws([] { ga::dsatur_coloring(ga::Graph(2, true)); }));
}

static void test_transitive_closure() {
    // 0 -> 1 -> 2, 3 -> 2, 4 isolated
    ga::Graph d(5, true);
    d.add_edge(0, 1);
    d.add_edge(1, 2);
    d.add_edge(3, 2);
    auto r = ga::transitive_closure(d);
    CHECK(r[0][0] && r[0][1] && r[0][2] && !r[0][3] && !r[0][4]);
    CHECK(!r[1][0] && r[1][2]);
    CHECK(!r[2][0] && !r[2][1] && r[2][2]);
    CHECK(r[3][2] && !r[3][0]);
    CHECK(r[4][4] && !r[4][0]);

    // A directed cycle makes every member reach every other.
    ga::Graph c(3, true);
    c.add_edge(0, 1);
    c.add_edge(1, 2);
    c.add_edge(2, 0);
    auto rc = ga::transitive_closure(c);
    bool all = true;
    for (int u = 0; u < 3; ++u)
        for (int v = 0; v < 3; ++v) all = all && rc[u][v];
    CHECK(all);

    // Undirected: same-component relation, symmetric.
    ga::Graph u(4);
    u.add_edge(0, 1);
    u.add_edge(2, 3);
    auto ru = ga::transitive_closure(u);
    CHECK(ru[0][1] && ru[1][0] && ru[2][3] && ru[3][2]);
    CHECK(!ru[0][2] && !ru[3][1]);

    CHECK(ga::transitive_closure(ga::Graph(0)).empty());
}

static void test_transitive_reduction() {
    // 0->1->2->3 plus shortcuts 0->2, 0->3, 1->3 and a parallel 0->1.
    ga::Graph d(4, true);
    d.add_edge(0, 1, 5);
    d.add_edge(0, 1, 9);
    d.add_edge(1, 2);
    d.add_edge(2, 3);
    d.add_edge(0, 2);
    d.add_edge(0, 3);
    d.add_edge(1, 3);
    ga::Graph r = ga::transitive_reduction(d);
    CHECK(r.directed());
    CHECK(r.edge_count() == 3);
    CHECK(r.neighbors(0).size() == 1 && r.neighbors(0)[0].to == 1 && r.neighbors(0)[0].weight == 5);
    CHECK(r.neighbors(1).size() == 1 && r.neighbors(1)[0].to == 2);
    CHECK(r.neighbors(2).size() == 1 && r.neighbors(2)[0].to == 3);
    CHECK(ga::transitive_closure(r) == ga::transitive_closure(d));

    // Diamond 0->{1,2}->3 is already minimal.
    ga::Graph m(4, true);
    m.add_edge(0, 1);
    m.add_edge(0, 2);
    m.add_edge(1, 3);
    m.add_edge(2, 3);
    CHECK(ga::transitive_reduction(m).edge_count() == 4);
    m.add_edge(0, 3);  // now redundant
    CHECK(ga::transitive_reduction(m).edge_count() == 4);

    ga::Graph cyc(2, true);
    cyc.add_edge(0, 1);
    cyc.add_edge(1, 0);
    CHECK(throws([&] { ga::transitive_reduction(cyc); }));
    CHECK(throws([&] { ga::transitive_reduction(ga::Graph(2)); }));
    CHECK(ga::transitive_reduction(ga::Graph(3, true)).edge_count() == 0);
}

static void test_eccentricities() {
    // Path 0-1-2-3-4: ends have eccentricity 4, the middle 2.
    ga::Graph p(5);
    for (int i = 0; i + 1 < 5; ++i) p.add_edge(i, i + 1, 10);  // weights ignored
    CHECK(ga::eccentricities(p) == std::vector<int>({4, 3, 2, 3, 4}));
    CHECK(ga::hop_diameter(p) == 4);
    CHECK(ga::hop_radius(p) == 2);

    // Star: centre 0 has eccentricity 1, leaves 2.
    ga::Graph s(4);
    for (int i = 1; i < 4; ++i) s.add_edge(0, i);
    CHECK(ga::eccentricities(s) == std::vector<int>({1, 2, 2, 2}));
    CHECK(ga::hop_diameter(s) == 2 && ga::hop_radius(s) == 1);

    // Disconnected graph: unreachable vertices give -1.
    ga::Graph d(3);
    d.add_edge(0, 1);
    CHECK(ga::eccentricities(d) == std::vector<int>({-1, -1, -1}));
    CHECK(ga::hop_diameter(d) == -1 && ga::hop_radius(d) == -1);

    // Directed cycle 0->1->2->0 is strongly connected; a path is not.
    ga::Graph c(3, true);
    c.add_edge(0, 1);
    c.add_edge(1, 2);
    c.add_edge(2, 0);
    CHECK(ga::eccentricities(c) == std::vector<int>({2, 2, 2}));
    ga::Graph dp(2, true);
    dp.add_edge(0, 1);
    CHECK(ga::eccentricities(dp) == std::vector<int>({1, -1}));
    CHECK(ga::hop_diameter(dp) == -1);

    CHECK(ga::hop_diameter(ga::Graph(1)) == 0 && ga::hop_radius(ga::Graph(1)) == 0);
    CHECK(ga::hop_diameter(ga::Graph(0)) == 0);
}

static void test_count_shortest_paths() {
    // Two diamonds in a row: 0 - {1,2} - 3 - {4,5} - 6, undirected.
    ga::Graph g(8);
    g.add_edge(0, 1);
    g.add_edge(0, 2);
    g.add_edge(1, 3);
    g.add_edge(2, 3);
    g.add_edge(3, 4);
    g.add_edge(3, 5);
    g.add_edge(4, 6);
    g.add_edge(5, 6);
    // Vertex 7 is isolated.
    CHECK((ga::count_shortest_paths(g, 0) ==
           std::vector<unsigned long long>{1, 1, 1, 2, 2, 2, 4, 0}));
    CHECK(ga::count_shortest_paths(g, 6)[0] == 4);
    CHECK(ga::count_shortest_paths(g, 7)[7] == 1);

    // A longer route does not add to the count; a parallel edge does.
    ga::Graph d(4, true);
    d.add_edge(0, 1);
    d.add_edge(1, 3);
    d.add_edge(0, 2);
    d.add_edge(2, 1);
    d.add_edge(0, 3);
    CHECK((ga::count_shortest_paths(d, 0) ==
           std::vector<unsigned long long>{1, 1, 1, 1}));
    d.add_edge(0, 3);
    CHECK(ga::count_shortest_paths(d, 0)[3] == 2);
    // Direction matters.
    CHECK((ga::count_shortest_paths(d, 3) ==
           std::vector<unsigned long long>{0, 0, 0, 1}));

    // n x n grid graph: shortest corner-to-corner paths = C(2(n-1), n-1).
    const int n = 5;
    ga::Graph grid(n * n);
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) {
            if (r + 1 < n) grid.add_edge(r * n + c, (r + 1) * n + c);
            if (c + 1 < n) grid.add_edge(r * n + c, r * n + c + 1);
        }
    CHECK(ga::count_shortest_paths(grid, 0)[n * n - 1] == 70);

    CHECK(throws([&] { ga::count_shortest_paths(g, 8); }));
}

static void test_widest_path() {
    // 0 -> 3 directly has width 2; going 0 -> 1 -> 2 -> 3 allows 5.
    ga::Graph g(5, true);
    g.add_edge(0, 3, 2);
    g.add_edge(0, 1, 9);
    g.add_edge(1, 2, 5);
    g.add_edge(2, 3, 7);
    g.add_edge(1, 3, 1);
    auto wp = ga::widest_path(g, 0);
    CHECK(wp.width[0] == ga::INF);
    CHECK(wp.width[1] == 9 && wp.width[2] == 5 && wp.width[3] == 5);
    CHECK((wp.path_to(3) == std::vector<int>{0, 1, 2, 3}));
    CHECK((wp.path_to(0) == std::vector<int>{0}));
    CHECK(!wp.reachable(4) && wp.path_to(4).empty());

    // Undirected, with negative weights and a self-loop.
    ga::Graph u(4);
    u.add_edge(0, 1, -3);
    u.add_edge(1, 2, 10);
    u.add_edge(0, 2, -5);
    u.add_edge(2, 2, -100);
    auto wu = ga::widest_path(u, 0);
    CHECK(wu.width[1] == -3 && wu.width[2] == -3);
    CHECK((wu.path_to(2) == std::vector<int>{0, 1, 2}));
    CHECK(!wu.reachable(3));
    CHECK(throws([&] { ga::widest_path(u, 4); }));
}

static bool covers(const ga::BipartiteVertexCover& c, int n_left, int n_right,
                   const std::vector<std::vector<int>>& adj) {
    std::vector<bool> l(n_left, false), r(n_right, false);
    for (int u : c.left) l[u] = true;
    for (int v : c.right) r[v] = true;
    for (int u = 0; u < n_left; ++u)
        for (int v : adj[u])
            if (!l[u] && !r[v]) return false;
    return true;
}

static void test_min_vertex_cover() {
    std::vector<std::vector<int>> adj{{0, 1}, {0}, {1, 2}};
    auto c = ga::min_vertex_cover(3, 3, adj);
    CHECK(c.left.size() + c.right.size() == 3);
    CHECK(covers(c, 3, 3, adj));

    // Star: one right vertex touches every left vertex, so it alone covers.
    std::vector<std::vector<int>> star{{0}, {0}, {0}, {0}};
    auto s = ga::min_vertex_cover(4, 1, star);
    CHECK(s.left.empty() && (s.right == std::vector<int>{0}));

    // Left 0 is adjacent to everything; right 0 has degree 1.
    std::vector<std::vector<int>> hub{{0, 1, 2}, {1}, {2}};
    auto h = ga::min_vertex_cover(3, 3, hub);
    CHECK(h.left.size() + h.right.size() == static_cast<std::size_t>(ga::hopcroft_karp(3, 3, hub).size));
    CHECK(covers(h, 3, 3, hub));

    // Edgeless and empty graphs need no cover.
    std::vector<std::vector<int>> none(3);
    auto n = ga::min_vertex_cover(3, 2, none);
    CHECK(n.left.empty() && n.right.empty());
    CHECK(ga::min_vertex_cover(0, 0, {}).left.empty());

    // Brute-force check on random small graphs.
    unsigned seed = 7;
    auto rnd = [&] { seed = seed * 1103515245u + 12345u; return (seed >> 16) & 0x7fff; };
    for (int iter = 0; iter < 200; ++iter) {
        int nl = 1 + rnd() % 5, nr = 1 + rnd() % 5;
        std::vector<std::vector<int>> g(nl);
        for (int u = 0; u < nl; ++u)
            for (int v = 0; v < nr; ++v)
                if (rnd() % 3 == 0) g[u].push_back(v);
        auto cov = ga::min_vertex_cover(nl, nr, g);
        std::size_t best = static_cast<std::size_t>(nl + nr);
        for (int mask = 0; mask < (1 << (nl + nr)); ++mask) {
            ga::BipartiteVertexCover t;
            for (int u = 0; u < nl; ++u) if (mask >> u & 1) t.left.push_back(u);
            for (int v = 0; v < nr; ++v) if (mask >> (nl + v) & 1) t.right.push_back(v);
            if (covers(t, nl, nr, g)) best = std::min(best, t.left.size() + t.right.size());
        }
        CHECK(covers(cov, nl, nr, g) && cov.left.size() + cov.right.size() == best);
    }

    auto m = ga::hopcroft_karp(3, 3, adj);
    CHECK(throws([&] { ga::min_vertex_cover(2, 3, adj, m); }));
}

static void test_sum_of_distances() {
    // LeetCode 834 example: edges 0-1, 0-2, 2-3, 2-4, 2-5.
    ga::Graph t(6);
    t.add_edge(0, 1);
    t.add_edge(0, 2);
    t.add_edge(2, 3);
    t.add_edge(2, 4);
    t.add_edge(2, 5);
    CHECK((ga::sum_of_distances(t) == std::vector<long long>{8, 12, 6, 10, 10, 10}));

    // Weighted: agrees with summing Dijkstra distances from every source.
    ga::Graph w(7);
    w.add_edge(0, 1, 4);
    w.add_edge(0, 2, 1);
    w.add_edge(2, 3, 7);
    w.add_edge(3, 4, 2);
    w.add_edge(3, 5, 3);
    w.add_edge(1, 6, 5);
    std::vector<long long> got = ga::sum_of_distances(w);
    for (int s = 0; s < w.size(); ++s) {
        long long total = 0;
        for (long long d : ga::dijkstra(w, s).dist) total += d;
        CHECK(got[s] == total);
    }

    ga::Graph path(4);
    for (int i = 0; i < 3; ++i) path.add_edge(i, i + 1);
    CHECK((ga::sum_of_distances(path) == std::vector<long long>{6, 4, 4, 6}));
    CHECK((ga::sum_of_distances(ga::Graph(1)) == std::vector<long long>{0}));
    CHECK(throws([] { ga::sum_of_distances(ga::Graph(0)); }));
    CHECK(throws([] { ga::sum_of_distances(ga::Graph(2)); }));
}

static void test_tree_max_independent_set() {
    auto independent = [](const ga::Graph& g, const std::vector<int>& set) {
        std::vector<char> in(g.size(), 0);
        for (int v : set) in[v] = 1;
        for (int u = 0; u < g.size(); ++u)
            for (const auto& e : g.neighbors(u))
                if (in[u] && in[e.to]) return false;
        return true;
    };
    // Star: all leaves beat the hub.
    ga::Graph star(5);
    for (int i = 1; i < 5; ++i) star.add_edge(0, i);
    CHECK((ga::tree_max_independent_set(star) == std::vector<int>{1, 2, 3, 4}));

    // Path of 5: alternate vertices.
    ga::Graph path(5);
    for (int i = 0; i < 4; ++i) path.add_edge(i, i + 1);
    CHECK((ga::tree_max_independent_set(path) == std::vector<int>{0, 2, 4}));

    // Path of 4 has size 2 and must stay independent.
    ga::Graph p4(4);
    for (int i = 0; i < 3; ++i) p4.add_edge(i, i + 1);
    auto s4 = ga::tree_max_independent_set(p4);
    CHECK(s4.size() == 2 && independent(p4, s4));

    // Brute force over every subset of a 9-vertex tree.
    ga::Graph t(9);
    int edges[8][2] = {{0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 5}, {5, 6}, {5, 7}, {7, 8}};
    for (auto& e : edges) t.add_edge(e[0], e[1]);
    std::size_t best = 0;
    for (int mask = 0; mask < (1 << 9); ++mask) {
        std::vector<int> set;
        for (int v = 0; v < 9; ++v)
            if (mask >> v & 1) set.push_back(v);
        if (independent(t, set)) best = std::max(best, set.size());
    }
    auto got = ga::tree_max_independent_set(t);
    CHECK(got.size() == best && independent(t, got));

    CHECK((ga::tree_max_independent_set(ga::Graph(1)) == std::vector<int>{0}));
    CHECK(throws([] { ga::tree_max_independent_set(ga::Graph(0)); }));
    CHECK(throws([] { ga::tree_max_independent_set(ga::Graph(3)); }));
}

static void test_tree_min_dominating_set() {
    auto dominates = [](const ga::Graph& g, const std::vector<int>& set) {
        std::vector<char> ok(g.size(), 0);
        for (int v : set) {
            ok[v] = 1;
            for (const auto& e : g.neighbors(v)) ok[e.to] = 1;
        }
        for (char c : ok)
            if (!c) return false;
        return true;
    };
    // Star: the hub alone.
    ga::Graph star(6);
    for (int i = 1; i < 6; ++i) star.add_edge(0, i);
    CHECK((ga::tree_min_dominating_set(star) == std::vector<int>{0}));

    // Path of 6 needs 2 ({1, 4}).
    ga::Graph path(6);
    for (int i = 0; i < 5; ++i) path.add_edge(i, i + 1);
    auto sp = ga::tree_min_dominating_set(path);
    CHECK(sp.size() == 2 && dominates(path, sp));

    // Path of 7 needs 3.
    ga::Graph p7(7);
    for (int i = 0; i < 6; ++i) p7.add_edge(i, i + 1);
    auto s7 = ga::tree_min_dominating_set(p7);
    CHECK(s7.size() == 3 && dominates(p7, s7));

    // Brute force over every subset of a 10-vertex tree.
    ga::Graph t(10);
    int edges[9][2] = {{0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 5}, {5, 6}, {5, 7}, {7, 8}, {8, 9}};
    for (auto& e : edges) t.add_edge(e[0], e[1]);
    std::size_t best = 10;
    for (int mask = 0; mask < (1 << 10); ++mask) {
        std::vector<int> set;
        for (int v = 0; v < 10; ++v)
            if (mask >> v & 1) set.push_back(v);
        if (dominates(t, set)) best = std::min(best, set.size());
    }
    auto got = ga::tree_min_dominating_set(t);
    CHECK(got.size() == best && dominates(t, got));
    CHECK(std::is_sorted(got.begin(), got.end()));

    CHECK((ga::tree_min_dominating_set(ga::Graph(1)) == std::vector<int>{0}));
    ga::Graph two(2);
    two.add_edge(0, 1);
    CHECK(ga::tree_min_dominating_set(two).size() == 1);
    CHECK(throws([] { ga::tree_min_dominating_set(ga::Graph(0)); }));
    CHECK(throws([] { ga::tree_min_dominating_set(ga::Graph(3)); }));
}

int main() {
    test_construction();
    test_traversals();
    test_dijkstra();
    test_astar();
    test_zero_one_bfs();
    test_bellman_ford();
    test_topological_sort();
    test_find_directed_cycle();
    test_topological_levels();
    test_disjoint_set();
    test_kruskal();
    test_prim();
    test_floyd_warshall();
    test_johnson();
    test_scc();
    test_condensation();
    test_cut_structure();
    test_bipartite();
    test_max_flow();
    test_lca();
    test_eulerian_path();
    test_longest_path_dag();
    test_hopcroft_karp();
    test_core_decomposition();
    test_count_paths_dag();
    test_find_odd_cycle();
    test_girth();
    test_tree_diameter_and_centers();
    test_subtree_sizes();
    test_tree_centroids();
    test_sum_of_distances();
    test_tree_max_independent_set();
    test_tree_min_dominating_set();
    test_dsatur_coloring();
    test_transitive_closure();
    test_transitive_reduction();
    test_eccentricities();
    test_count_shortest_paths();
    test_widest_path();
    test_min_vertex_cover();
    std::printf("%d passed, %d failed\n", passed, failures);
    return failures == 0 ? 0 : 1;
}
