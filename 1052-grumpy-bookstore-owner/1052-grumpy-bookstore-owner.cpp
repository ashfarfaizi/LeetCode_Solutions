/*
 * Approach: Customers in non-grumpy minutes are always satisfied. Slide a
 * window of length `minutes` and track the extra customers it would rescue
 * (those in grumpy minutes inside the window); add the best window's gain.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxSatisfied(vector<int>& customers, vector<int>& grumpy, int minutes) {
        int n = customers.size(), base = 0, gain = 0, bestGain = 0;
        for (int i = 0; i < n; ++i) {
            if (!grumpy[i]) base += customers[i];
            else gain += customers[i];
            if (i >= minutes && grumpy[i - minutes]) gain -= customers[i - minutes];
            bestGain = max(bestGain, gain);
        }
        return base + bestGain;
    }
};
