/*
 * Approach: DP over keypad digits. For each step, the number of ways to end
 * on digit d is the sum of ways to end on every digit a knight can jump from
 * to reach d. Keep only the previous layer (10 counters), mod 1e9+7.
 * Time: O(n * 10)  Space: O(1)
 */
class Solution {
public:
    int knightDialer(int n) {
        const int MOD = 1e9 + 7;
        const vector<vector<int>> moves = {
            {4, 6}, {6, 8}, {7, 9}, {4, 8}, {0, 3, 9},
            {}, {0, 1, 7}, {2, 6}, {1, 3}, {2, 4}};
        vector<long long> cur(10, 1);
        for (int step = 1; step < n; ++step) {
            vector<long long> nxt(10, 0);
            for (int d = 0; d < 10; ++d)
                for (int from : moves[d])
                    nxt[d] = (nxt[d] + cur[from]) % MOD;
            cur.swap(nxt);
        }
        long long total = 0;
        for (long long c : cur) total = (total + c) % MOD;
        return (int)total;
    }
};
