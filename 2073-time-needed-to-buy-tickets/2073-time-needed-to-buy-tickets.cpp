/*
 * Approach: count how many tickets each person buys before person k finishes.
 * People at or before k buy at most tickets[k]; people after k get one fewer
 * round, so they buy at most tickets[k] - 1.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int timeRequiredToBuy(vector<int>& tickets, int k) {
        int time = 0;
        for (int i = 0; i < (int)tickets.size(); ++i)
            time += min(tickets[i], i <= k ? tickets[k] : tickets[k] - 1);
        return time;
    }
};
