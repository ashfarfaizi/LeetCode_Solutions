/*
 * Approach: Interval DP. Merging k piles into one reduces the count by k-1,
 * so the answer exists only if (n-1) % (k-1) == 0. dp[i][j] is the minimum
 * cost to merge stones[i..j] into as few piles as possible, i.e. into
 * ((j-i) % (k-1)) + 1 piles. Split at mid stepping by k-1 so the left part
 * collapses to exactly one pile; when the whole interval can become one pile,
 * add the interval sum (the cost of the final merge).
 *
 * Time:  O(n^3 / k)
 * Space: O(n^2)
 */
class Solution {
public:
    int mergeStones(vector<int>& stones, int k) {
        int n = stones.size();
        if ((n - 1) % (k - 1) != 0) return -1;
        vector<int> pre(n + 1, 0);
        for (int i = 0; i < n; ++i) pre[i + 1] = pre[i] + stones[i];
        vector<vector<int>> dp(n, vector<int>(n, 0));
        for (int len = k; len <= n; ++len) {
            for (int i = 0; i + len - 1 < n; ++i) {
                int j = i + len - 1;
                dp[i][j] = INT_MAX;
                for (int mid = i; mid < j; mid += k - 1)
                    dp[i][j] = min(dp[i][j], dp[i][mid] + dp[mid + 1][j]);
                if ((len - 1) % (k - 1) == 0) dp[i][j] += pre[j + 1] - pre[i];
            }
        }
        return dp[0][n - 1];
    }
};
