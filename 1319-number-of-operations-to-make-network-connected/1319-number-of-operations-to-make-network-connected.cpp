/*
 * Approach: Need at least n-1 cables. With enough cables, every extra cable
 * can bridge two components, so the answer is (number of components - 1).
 * Count components with union-find.
 * Time: O(n + m * alpha(n))  Space: O(n)
 */
class Solution {
    vector<int> parent;
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
public:
    int makeConnected(int n, vector<vector<int>>& connections) {
        if ((int)connections.size() < n - 1) return -1;
        parent.resize(n);
        iota(parent.begin(), parent.end(), 0);
        int components = n;
        for (auto& c : connections) {
            int a = find(c[0]), b = find(c[1]);
            if (a != b) { parent[a] = b; --components; }
        }
        return components - 1;
    }
};
