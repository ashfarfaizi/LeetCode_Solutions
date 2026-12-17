/*
 * Approach: Build an adjacency list. The two ends of the array are the
 * only values with a single neighbour; start from one and walk, always
 * stepping to the neighbour that isn't the previous element.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    vector<int> restoreArray(vector<vector<int>>& adjacentPairs) {
        unordered_map<int, vector<int>> adj;
        for (const auto& p : adjacentPairs) {
            adj[p[0]].push_back(p[1]);
            adj[p[1]].push_back(p[0]);
        }
        int start = 0;
        for (const auto& [v, nb] : adj) {
            if (nb.size() == 1) {
                start = v;
                break;
            }
        }
        int n = adjacentPairs.size() + 1;
        vector<int> res;
        res.reserve(n);
        res.push_back(start);
        int prev = start, cur = adj[start][0];
        while ((int)res.size() < n) {
            res.push_back(cur);
            const auto& nb = adj[cur];
            int next = (nb[0] == prev && nb.size() > 1) ? nb[1] : nb[0];
            prev = cur;
            cur = next;
        }
        return res;
    }
};
