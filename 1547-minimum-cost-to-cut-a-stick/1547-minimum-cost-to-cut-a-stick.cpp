/*
 * Approach: Interval DP. Sort the cuts and add the endpoints 0 and n.
 * dp[i][j] is the cheapest way to make every cut strictly between points
 * i and j. Choosing cut k first costs (p[j] - p[i]) and splits the work
 * into dp[i][k] + dp[k][j]. Fill intervals in increasing width.
 *
 * Time:  O(m^3) where m is the number of cuts
 * Space: O(m^2)
 */
class Solution {
public:
    int minCost(int n, vector<int>& cuts) {
        vector<int> p(cuts);
        p.push_back(0);
        p.push_back(n);
        sort(p.begin(), p.end());
        int m = p.size();
        vector<vector<int>> dp(m, vector<int>(m, 0));
        for (int width = 2; width < m; ++width) {
            for (int i = 0; i + width < m; ++i) {
                int j = i + width;
                int best = INT_MAX;
                for (int k = i + 1; k < j; ++k) best = min(best, dp[i][k] + dp[k][j]);
                dp[i][j] = best + p[j] - p[i];
            }
        }
        return dp[0][m - 1];
    }
};
