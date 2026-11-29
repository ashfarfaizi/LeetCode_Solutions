/*
 * Approach: split the score into (values[i] + i) + (values[j] - j). Scan j
 * left to right, keeping the best values[i] + i seen so far.
 * Time: O(n)   Space: O(1)
 */
class Solution {
public:
    int maxScoreSightseeingPair(vector<int>& values) {
        int bestLeft = values[0], ans = INT_MIN;
        for (int j = 1; j < (int)values.size(); j++) {
            ans = max(ans, bestLeft + values[j] - j);
            bestLeft = max(bestLeft, values[j] + j);
        }
        return ans;
    }
};
