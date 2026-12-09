/*
 * Approach: a lucky number is the minimum of its row and the maximum of its
 * column. Because all values are distinct there is at most one: the largest
 * row-minimum equals the smallest column-maximum exactly when it exists.
 *
 * Time:  O(m * n)
 * Space: O(1)
 */
class Solution {
public:
    vector<int> luckyNumbers(vector<vector<int>>& matrix) {
        int maxRowMin = INT_MIN;
        for (auto& row : matrix) maxRowMin = max(maxRowMin, *min_element(row.begin(), row.end()));
        int minColMax = INT_MAX;
        for (size_t c = 0; c < matrix[0].size(); ++c) {
            int colMax = INT_MIN;
            for (auto& row : matrix) colMax = max(colMax, row[c]);
            minColMax = min(minColMax, colMax);
        }
        if (maxRowMin == minColMax) return {maxRowMin};
        return {};
    }
};
