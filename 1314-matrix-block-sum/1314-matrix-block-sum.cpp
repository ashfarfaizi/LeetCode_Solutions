/*
 * Approach: Build a 2D prefix-sum table with a zero border, then answer each
 * cell's block sum by inclusion-exclusion over the clamped rectangle
 * [i-k, i+k] x [j-k, j+k].
 *
 * Time:  O(m * n)
 * Space: O(m * n) for the prefix table.
 */
class Solution {
public:
    vector<vector<int>> matrixBlockSum(vector<vector<int>>& mat, int k) {
        int m = int(mat.size()), n = int(mat[0].size());
        vector<vector<int>> pre(m + 1, vector<int>(n + 1, 0));
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j)
                pre[i + 1][j + 1] = mat[i][j] + pre[i][j + 1] + pre[i + 1][j] - pre[i][j];

        vector<vector<int>> answer(m, vector<int>(n));
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j) {
                int r1 = max(0, i - k), c1 = max(0, j - k);
                int r2 = min(m, i + k + 1), c2 = min(n, j + k + 1);
                answer[i][j] = pre[r2][c2] - pre[r1][c2] - pre[r2][c1] + pre[r1][c1];
            }
        return answer;
    }
};
