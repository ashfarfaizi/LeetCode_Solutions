/*
 * Approach: Allocate an n x m result and copy grid[i][j] into res[j][i].
 * Time: O(m * n)  Space: O(m * n) for the output
 */
class Solution {
public:
    vector<vector<int>> transpose(vector<vector<int>>& matrix) {
        int m = matrix.size(), n = matrix[0].size();
        vector<vector<int>> res(n, vector<int>(m));
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j)
                res[j][i] = matrix[i][j];
        return res;
    }
};
