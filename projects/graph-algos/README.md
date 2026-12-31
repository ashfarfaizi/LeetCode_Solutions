# graph-algos

A small header-only C++17 library of classic graph algorithms, written to be
easy to read and easy to drop into a contest or side project.

## Features

- `ga::Graph` — weighted adjacency-list graph (directed or undirected)
- `bfs_order`, `bfs_distances`, `dfs_order` traversals
- `connected_components` labelling
- `count_shortest_paths` — how many fewest-hop paths reach each vertex
  from a source, in one BFS (`graph.hpp`)
- `eccentricities`, `hop_diameter` and `hop_radius` in BFS hops, for
  connected (or strongly connected) graphs (`graph.hpp`)
- `dijkstra` single-source shortest paths with `path_to` reconstruction
  (`shortest_paths.hpp`)
- `zero_one_bfs` for graphs with 0/1 edge weights in O(V + E)
  (`shortest_paths.hpp`)
- `astar` point-to-point search with a caller-supplied admissible heuristic,
  returning the cost, the path and how many vertices were expanded
  (`shortest_paths.hpp`)
- `widest_path` maximum-bottleneck paths from a source (largest possible
  minimum edge weight), with `path_to` reconstruction (`shortest_paths.hpp`)
- `bellman_ford` for negative weights, with negative-cycle detection
- `topological_sort` (Kahn, smallest-id-first) and `has_cycle` for DAGs
  (`topo.hpp`)
- `find_directed_cycle` returns one concrete cycle (vertices in edge order)
  when a directed graph is not a DAG, e.g. to report circular dependencies
  (`topo.hpp`)
- `topological_levels` groups a DAG's vertices into dependency layers that
  can each run in parallel, e.g. for build or course scheduling (`topo.hpp`)
- `longest_path_dag` critical path (heaviest path) of a DAG in O(V + E),
  returning the length and the vertices on it (`topo.hpp`)
- `count_paths_dag` number of distinct paths from a source to every vertex
  of a DAG in O(V + E) (`topo.hpp`)
- `DisjointSet` (union-find) and `kruskal` minimum spanning forest
  (`mst.hpp`)
- `prim` minimum spanning forest using a lazy heap (`mst.hpp`)
- `floyd_warshall` all-pairs shortest paths with path reconstruction and
  negative-cycle detection (`shortest_paths.hpp`)
- `johnson` all-pairs shortest paths for sparse graphs with negative edges
  (Bellman-Ford potentials + Dijkstra from every vertex, O(V E log V)),
  returning the same `AllPairs` result as `floyd_warshall`
  (`shortest_paths.hpp`)
- `strongly_connected_components` (iterative Tarjan) with per-component
  grouping (`scc.hpp`)
- `condensation` builds the DAG of SCCs for reachability or DP over
  components (`scc.hpp`)
- `find_cut_structure` for bridges and articulation points of an undirected
  graph, safe with parallel edges (`bridges.hpp`)
- `is_bipartite` two-colouring with the colour of each vertex (`graph.hpp`)
- `find_odd_cycle` returns an odd cycle as proof a graph is not bipartite
  (`graph.hpp`)
- `girth` shortest cycle length of an undirected graph, aware of self-loops
  and parallel edges (`graph.hpp`)
- `MaxFlow` (Dinic) with per-edge flows and minimum-cut side, usable for
  bipartite matching (`flow.hpp`)
- `hopcroft_karp` maximum bipartite matching in O(E sqrt V) from plain
  left-to-right adjacency lists, returning both sides' partners
  (`matching.hpp`)
- `min_vertex_cover` minimum vertex cover of a bipartite graph from a
  maximum matching via Konig's theorem; its complement is a maximum
  independent set (`matching.hpp`)
- `LCA` lowest common ancestor on a forest via binary lifting, with
  k-th ancestor and tree distance queries (`lca.hpp`)
- `eulerian_path` (Hierholzer) for directed or undirected graphs, handling
  self-loops and parallel edges (`euler.hpp`)
- `core_decomposition` k-core numbers, degeneracy and a peeling order for
  undirected graphs, plus `k_core(g, k)` to list a core's vertices
  (`cores.hpp`)
- `tree_diameter` (weighted double sweep, returning the path),
  `tree_centers` (leaf peeling), `tree_centroids` (most balanced split by
  vertex count), `subtree_sizes` (vertex counts under a chosen root) and
  `sum_of_distances` (each vertex's total weighted distance to all others,
  by re-rooting), `tree_max_independent_set` (largest set of pairwise
  non-adjacent vertices, by tree DP) and `tree_min_dominating_set` (fewest
  vertices covering every vertex or a neighbour, greedy from the leaves)
  for undirected trees (`tree.hpp`)
- `dsatur_coloring` vertex colouring heuristic (exact on bipartite graphs,
  cycles and wheels) and an `is_proper_coloring` checker (`coloring.hpp`)
- `transitive_closure` reachability matrix for directed or undirected
  graphs, one BFS per vertex in O(V (V + E)) (`reach.hpp`)
- `transitive_reduction` of a DAG: the fewest edges with the same
  reachability, e.g. to simplify a dependency graph (`reach.hpp`)

## Build and test

```sh
make test          # builds build/tests with -Wall -Wextra and runs it
```

or without make:

```sh
g++ -std=c++17 -Wall -Wextra -Iinclude tests/tests.cpp -o build/tests && ./build/tests
```

## Usage

```cpp
#include "graph.hpp"

ga::Graph g(4);
g.add_edge(0, 1);
g.add_edge(1, 2);
auto dist = ga::bfs_distances(g, 0);  // {0, 1, 2, -1}
```
