/*
 * Approach: DP over remainders. dp[r] holds the largest subset sum seen so
 * far whose remainder modulo 3 is r (or -inf if unreachable). For each
 * number, try adding it to every current state and keep the best value for
 * the resulting remainder. The answer is dp[0].
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int maxSumDivThree(vector<int>& nums) {
        const int NEG = INT_MIN / 2;
        array<int, 3> dp = {0, NEG, NEG};
        for (int x : nums) {
            array<int, 3> next = dp;
            for (int r = 0; r < 3; ++r) {
                if (dp[r] == NEG) continue;
                int s = dp[r] + x;
                next[s % 3] = max(next[s % 3], s);
            }
            dp = next;
        }
        return dp[0];
    }
};
