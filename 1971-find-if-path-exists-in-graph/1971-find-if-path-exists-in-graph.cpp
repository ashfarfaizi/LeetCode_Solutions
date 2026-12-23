/*
 * Approach: Union-Find with path compression and union by size. Merge the
 * endpoints of every edge, then the path exists exactly when source and
 * destination end up in the same component.
 *
 * Time:  O((n + e) * α(n)) - near-linear in vertices plus edges.
 * Space: O(n)              - parent and size arrays.
 */
class Solution {
public:
    bool validPath(int n, vector<vector<int>>& edges, int source, int destination) {
        parent.resize(n);
        sz.assign(n, 1);
        iota(parent.begin(), parent.end(), 0);
        for (const auto& e : edges) unite(e[0], e[1]);
        return find(source) == find(destination);
    }

private:
    vector<int> parent, sz;

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (sz[a] < sz[b]) swap(a, b);
        parent[b] = a;
        sz[a] += sz[b];
    }
};
