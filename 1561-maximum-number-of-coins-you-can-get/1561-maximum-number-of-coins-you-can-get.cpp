/*
 * Approach: Greedy. Sort the piles. Bob should always get the smallest
 * remaining piles, so give him the bottom third; from the top two thirds,
 * Alice takes the largest and you take the second largest of each pair.
 * Time: O(n log n)  Space: O(1) extra
 */
class Solution {
public:
    int maxCoins(vector<int>& piles) {
        sort(piles.begin(), piles.end());
        int n = piles.size() / 3, total = 0;
        for (int i = (int)piles.size() - 2, k = 0; k < n; i -= 2, ++k)
            total += piles[i];
        return total;
    }
};
