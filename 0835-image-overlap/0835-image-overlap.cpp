/*
 * Approach: collect the coordinates of 1s in each image. For every pair
 * (a from img1, b from img2) the translation b - a is a candidate; count
 * how often each translation occurs and return the maximum count.
 * Time: O(p * q) where p, q are the number of ones (<= n^2), Space: O(n^2).
 */
class Solution {
public:
    int largestOverlap(vector<vector<int>>& img1, vector<vector<int>>& img2) {
        int n = img1.size();
        vector<pair<int,int>> a, b;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                if (img1[i][j]) a.push_back({i, j});
                if (img2[i][j]) b.push_back({i, j});
            }

        // shifts range over [-(n-1), n-1] in each axis
        int span = 2 * n - 1;
        vector<int> count(span * span, 0);
        int best = 0;
        for (auto [ai, aj] : a)
            for (auto [bi, bj] : b) {
                int key = (bi - ai + n - 1) * span + (bj - aj + n - 1);
                best = max(best, ++count[key]);
            }
        return best;
    }
};
