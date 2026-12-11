/*
 * Approach: In a DAG, a vertex with no incoming edge can't be reached from
 * anywhere else, so it must be in the answer; every other vertex is reachable
 * from some source. Return all vertices with in-degree zero.
 *
 * Time:  O(n + e)
 * Space: O(n)
 */
class Solution {
public:
    vector<int> findSmallestSetOfVertices(int n, vector<vector<int>>& edges) {
        vector<bool> hasIncoming(n, false);
        for (const auto& e : edges) hasIncoming[e[1]] = true;
        vector<int> result;
        for (int v = 0; v < n; ++v)
            if (!hasIncoming[v]) result.push_back(v);
        return result;
    }
};
