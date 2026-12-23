/*
 * Approach: If Alice gives x and receives y, the totals balance when
 * y = x + (sumBob - sumAlice) / 2. Put Bob's sizes in a hash set and, for
 * each of Alice's boxes, check whether the matching y exists.
 *
 * Time:  O(n + m) - one pass over each array.
 * Space: O(m)     - hash set of Bob's box sizes.
 */
class Solution {
public:
    vector<int> fairCandySwap(vector<int>& aliceSizes, vector<int>& bobSizes) {
        int sumA = accumulate(aliceSizes.begin(), aliceSizes.end(), 0);
        int sumB = accumulate(bobSizes.begin(), bobSizes.end(), 0);
        int delta = (sumB - sumA) / 2;
        unordered_set<int> bob(bobSizes.begin(), bobSizes.end());
        for (int x : aliceSizes) {
            if (bob.count(x + delta)) return {x, x + delta};
        }
        return {};
    }
};
