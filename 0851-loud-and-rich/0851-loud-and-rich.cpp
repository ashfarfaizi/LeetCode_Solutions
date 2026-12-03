/*
 * Approach: Build a graph from each person to everyone richer than them, then
 * DFS with memoization: answer[x] is x itself or the best answer among its
 * richer neighbours, comparing by quietness. The richer relation is acyclic
 * so the recursion terminates.
 * Time: O(n + m)  Space: O(n + m)
 */
class Solution {
public:
    vector<int> loudAndRich(vector<vector<int>>& richer, vector<int>& quiet) {
        int n = quiet.size();
        vector<vector<int>> richerThan(n);
        for (auto& r : richer) richerThan[r[1]].push_back(r[0]);
        vector<int> ans(n, -1);
        function<int(int)> dfs = [&](int x) -> int {
            if (ans[x] != -1) return ans[x];
            int best = x;
            for (int y : richerThan[x]) {
                int c = dfs(y);
                if (quiet[c] < quiet[best]) best = c;
            }
            return ans[x] = best;
        };
        for (int i = 0; i < n; ++i) dfs(i);
        return ans;
    }
};
