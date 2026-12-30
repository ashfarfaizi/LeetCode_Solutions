/*
 * Approach: Rerooting DP on a tree. A first DFS from node 0 computes subtree
 * sizes and the total distance from node 0 to everyone. Moving the root
 * from a parent p to its child c brings size[c] nodes one step closer and
 * the other n - size[c] nodes one step farther, so
 * ans[c] = ans[p] - size[c] + (n - size[c]). A second pass fills every node.
 * Iterative traversal avoids deep recursion on path-shaped trees.
 * Time: O(n), Space: O(n)
 */
class Solution {
public:
    vector<int> sumOfDistancesInTree(int n, vector<vector<int>>& edges) {
        vector<vector<int>> adj(n);
        for (const auto& e : edges) {
            adj[e[0]].push_back(e[1]);
            adj[e[1]].push_back(e[0]);
        }
        vector<int> parent(n, -1), order, depth(n, 0);
        order.reserve(n);
        vector<int> st = {0};
        parent[0] = 0;
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            order.push_back(u);
            for (int v : adj[u])
                if (parent[v] == -1) {
                    parent[v] = u;
                    depth[v] = depth[u] + 1;
                    st.push_back(v);
                }
        }
        vector<int> size(n, 1), ans(n, 0);
        for (int i = n - 1; i > 0; --i) size[parent[order[i]]] += size[order[i]];
        for (int d : depth) ans[0] += d;
        for (int i = 1; i < n; ++i) {
            int c = order[i];
            ans[c] = ans[parent[c]] - size[c] + (n - size[c]);
        }
        return ans;
    }
};
