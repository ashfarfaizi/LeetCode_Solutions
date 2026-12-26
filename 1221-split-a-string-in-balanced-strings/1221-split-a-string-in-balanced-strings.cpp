/*
 * Approach: Greedy. Track a running balance (+1 for 'R', -1 for 'L'); every
 * time it returns to zero, close off a piece. Cutting early never hurts.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int balancedStringSplit(string s) {
        int balance = 0, pieces = 0;
        for (char c : s) {
            balance += (c == 'R') ? 1 : -1;
            if (balance == 0) ++pieces;
        }
        return pieces;
    }
};
