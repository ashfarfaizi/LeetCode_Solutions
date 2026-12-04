/*
 * Approach: dp[i] = minimum height to shelve the first i books. For book i,
 * try making books j..i-1 the last shelf (walking j backwards while their
 * total thickness fits) and take dp[j] + tallest book on that shelf.
 * Time: O(n^2)  Space: O(n)
 */
class Solution {
public:
    int minHeightShelves(vector<vector<int>>& books, int shelfWidth) {
        int n = books.size();
        vector<int> dp(n + 1, INT_MAX);
        dp[0] = 0;
        for (int i = 1; i <= n; ++i) {
            int width = 0, height = 0;
            for (int j = i - 1; j >= 0; --j) {
                width += books[j][0];
                if (width > shelfWidth) break;
                height = max(height, books[j][1]);
                dp[i] = min(dp[i], dp[j] + height);
            }
        }
        return dp[n];
    }
};
