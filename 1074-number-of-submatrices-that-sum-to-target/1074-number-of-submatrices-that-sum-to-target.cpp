/*
 * Approach: fix a pair of rows (top, bottom) and collapse the columns between
 * them into a 1-D array of column sums. Counting subarrays with sum target
 * is then the classic prefix-sum + hash map trick.
 * Time: O(r^2 * c)   Space: O(c)
 */
class Solution {
public:
    int numSubmatrixSumTarget(vector<vector<int>>& matrix, int target) {
        int rows = matrix.size(), cols = matrix[0].size(), count = 0;
        for (int top = 0; top < rows; top++) {
            vector<int> colSum(cols, 0);
            for (int bottom = top; bottom < rows; bottom++) {
                for (int c = 0; c < cols; c++) colSum[c] += matrix[bottom][c];
                unordered_map<int, int> seen{{0, 1}};
                int prefix = 0;
                for (int c = 0; c < cols; c++) {
                    prefix += colSum[c];
                    auto it = seen.find(prefix - target);
                    if (it != seen.end()) count += it->second;
                    seen[prefix]++;
                }
            }
        }
        return count;
    }
};
