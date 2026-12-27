/*
 * Approach: For each row i add mat[i][i] and mat[i][n-1-i]; when n is odd the
 * centre cell was counted twice, so subtract it once.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int diagonalSum(vector<vector<int>>& mat) {
        int n = mat.size();
        int sum = 0;
        for (int i = 0; i < n; ++i) sum += mat[i][i] + mat[i][n - 1 - i];
        if (n % 2 == 1) sum -= mat[n / 2][n / 2];
        return sum;
    }
};
