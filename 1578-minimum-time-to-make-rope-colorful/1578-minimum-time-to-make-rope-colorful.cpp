/*
 * Approach: Greedy. Within each run of equal consecutive colors exactly one
 * balloon survives; keep the one with the largest removal time and pay for
 * the rest, i.e. add (sum of run - max of run) for every run.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int minCost(string colors, vector<int>& neededTime) {
        int n = colors.size(), total = 0;
        for (int i = 0; i < n;) {
            int j = i, sum = 0, best = 0;
            while (j < n && colors[j] == colors[i]) {
                sum += neededTime[j];
                best = max(best, neededTime[j]);
                ++j;
            }
            total += sum - best;
            i = j;
        }
        return total;
    }
};
