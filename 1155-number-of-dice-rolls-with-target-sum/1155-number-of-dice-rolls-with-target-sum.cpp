/*
 * Approach: dp[s] = ways to reach sum s with the dice rolled so far. For each
 * die, build the next row using a sliding prefix sum over the last k sums,
 * so each row costs O(target) instead of O(target * k).
 * Time: O(n * target)  Space: O(target)
 */
class Solution {
public:
    int numRollsToTarget(int n, int k, int target) {
        const int MOD = 1'000'000'007;
        vector<long long> dp(target + 1, 0);
        dp[0] = 1;
        for (int d = 0; d < n; ++d) {
            vector<long long> next(target + 1, 0);
            long long window = 0;
            for (int s = 1; s <= target; ++s) {
                window = (window + dp[s - 1]) % MOD;
                if (s - k - 1 >= 0) window = (window - dp[s - k - 1] + MOD) % MOD;
                next[s] = window;
            }
            dp = move(next);
        }
        return dp[target];
    }
};
