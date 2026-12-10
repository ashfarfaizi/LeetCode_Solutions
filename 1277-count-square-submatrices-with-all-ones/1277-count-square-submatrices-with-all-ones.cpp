/*
 * Approach: dp[i][j] is the side of the largest all-ones square whose
 * bottom-right corner is (i, j); it equals 1 + min of the top, left and
 * top-left neighbours. A cell with value v ends exactly v squares, so the
 * answer is the sum of all dp values. The matrix is reused as the dp table.
 *
 * Time:  O(m * n)
 * Space: O(1) extra
 */
class Solution {
public:
    int countSquares(vector<vector<int>>& matrix) {
        int total = 0;
        for (size_t i = 0; i < matrix.size(); ++i) {
            for (size_t j = 0; j < matrix[0].size(); ++j) {
                if (matrix[i][j] && i > 0 && j > 0)
                    matrix[i][j] = 1 + min({matrix[i - 1][j], matrix[i][j - 1], matrix[i - 1][j - 1]});
                total += matrix[i][j];
            }
        }
        return total;
    }
};
