/*
 * Approach: DP over pairs. dp[j][k] = length of the longest Fibonacci-like
 * subsequence ending with arr[j], arr[k] (j < k). The predecessor value is
 * arr[k] - arr[j]; if it exists at index i < j (hash lookup), then
 * dp[j][k] = dp[i][j] + 1, otherwise the pair alone counts as length 2.
 * Time: O(n^2)  Space: O(n^2)
 */
class Solution {
public:
    int lenLongestFibSubseq(vector<int>& arr) {
        int n = arr.size(), best = 0;
        unordered_map<int, int> pos;
        for (int i = 0; i < n; ++i) pos[arr[i]] = i;
        vector<vector<int>> dp(n, vector<int>(n, 2));
        for (int k = 0; k < n; ++k)
            for (int j = 0; j < k; ++j) {
                int need = arr[k] - arr[j];
                if (need >= arr[j]) continue;  // predecessor must be smaller than arr[j]
                auto it = pos.find(need);
                if (it != pos.end()) {
                    dp[j][k] = dp[it->second][j] + 1;
                    best = max(best, dp[j][k]);
                }
            }
        return best;
    }
};
