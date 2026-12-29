/*
 * Approach: Counting sort + greedy. Buying the cheapest bars first maximises
 * the count. Bucket costs (values are bounded) and buy from the cheapest
 * bucket upward while coins last.
 * Time: O(n + maxCost)  Space: O(maxCost)
 */
class Solution {
public:
    int maxIceCream(vector<int>& costs, int coins) {
        int mx = *max_element(costs.begin(), costs.end());
        vector<int> freq(mx + 1, 0);
        for (int c : costs) ++freq[c];
        int bought = 0;
        for (int c = 1; c <= mx && coins >= c; ++c) {
            int take = min(freq[c], coins / c);
            bought += take;
            coins -= take * c;
        }
        return bought;
    }
};
