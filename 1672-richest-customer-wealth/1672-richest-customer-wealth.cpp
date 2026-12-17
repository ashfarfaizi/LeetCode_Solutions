/*
 * Approach: Sum each customer's row and keep the running maximum.
 *
 * Time:  O(m * n)
 * Space: O(1)
 */
class Solution {
public:
    int maximumWealth(vector<vector<int>>& accounts) {
        int best = 0;
        for (const auto& row : accounts) {
            int total = 0;
            for (int x : row) total += x;
            best = max(best, total);
        }
        return best;
    }
};
