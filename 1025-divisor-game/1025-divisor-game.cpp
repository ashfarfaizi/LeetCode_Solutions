/*
 * Approach: Game DP. win[i] is true if the player to move with number i can
 * force a win: some proper divisor x of i leaves the opponent in a losing
 * state win[i - x] == false. (Filling the table reveals the pattern that the
 * first player wins exactly when n is even, but the DP shows why.)
 *
 * Time:  O(n * sqrt(n))
 * Space: O(n)
 */
class Solution {
public:
    bool divisorGame(int n) {
        vector<bool> win(n + 1, false);
        for (int i = 2; i <= n; ++i) {
            for (int x = 1; x * x <= i && !win[i]; ++x) {
                if (i % x != 0) continue;
                if (!win[i - x]) win[i] = true;
                int other = i / x;
                if (other < i && !win[i - other]) win[i] = true;
            }
        }
        return win[n];
    }
};
