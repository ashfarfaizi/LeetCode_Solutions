/*
 * Approach: Cells on the same top-left to bottom-right diagonal share the
 * value i - j. Walk each diagonal starting from the first row and first
 * column, copy its values out, sort them, and write them back in order.
 *
 * Time:  O(m * n * log(min(m, n)))
 * Space: O(min(m, n)) for one diagonal buffer
 */
class Solution {
public:
    vector<vector<int>> diagonalSort(vector<vector<int>>& mat) {
        int m = mat.size(), n = mat[0].size();
        vector<int> buf;
        auto sortDiagonal = [&](int r, int c) {
            buf.clear();
            for (int i = r, j = c; i < m && j < n; ++i, ++j) buf.push_back(mat[i][j]);
            sort(buf.begin(), buf.end());
            int k = 0;
            for (int i = r, j = c; i < m && j < n; ++i, ++j) mat[i][j] = buf[k++];
        };
        for (int r = 0; r < m; ++r) sortDiagonal(r, 0);
        for (int c = 1; c < n; ++c) sortDiagonal(0, c);
        return mat;
    }
};
