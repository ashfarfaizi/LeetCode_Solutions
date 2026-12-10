/*
 * Approach: Josephus recurrence. With 0-indexed positions, the survivor of a
 * circle of size i is (survivor(i - 1) + k) mod i, starting from 0 for a
 * single person. Convert to 1-indexed at the end.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int findTheWinner(int n, int k) {
        int winner = 0;
        for (int i = 2; i <= n; ++i) winner = (winner + k) % i;
        return winner + 1;
    }
};
