/*
 * Approach: Multi-source BFS over states (node, mask of visited nodes).
 * Start from every node with only its own bit set. Each edge costs one
 * step, so the first time BFS reaches a state whose mask covers all nodes
 * gives the shortest walk length.
 *
 * Time:  O(2^n * n^2) - 2^n * n states, each scanning up to n neighbours.
 * Space: O(2^n * n)   - the visited table and queue.
 */
class Solution {
public:
    int shortestPathLength(vector<vector<int>>& graph) {
        const int n = graph.size();
        const int full = (1 << n) - 1;
        if (n == 1) return 0;
        vector<vector<char>> seen(n, vector<char>(1 << n, 0));
        queue<pair<int, int>> q;
        for (int i = 0; i < n; ++i) {
            seen[i][1 << i] = 1;
            q.push({i, 1 << i});
        }
        for (int steps = 1; !q.empty(); ++steps) {
            for (int sz = q.size(); sz > 0; --sz) {
                auto [u, mask] = q.front();
                q.pop();
                for (int v : graph[u]) {
                    int nm = mask | (1 << v);
                    if (nm == full) return steps;
                    if (!seen[v][nm]) {
                        seen[v][nm] = 1;
                        q.push({v, nm});
                    }
                }
            }
        }
        return -1;
    }
};
