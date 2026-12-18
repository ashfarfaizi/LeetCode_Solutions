/*
 * Approach: two pointers per row. Swapping row[i] and row[j] and inverting
 * both does the flip and invert in one pass; the middle cell (i == j) is
 * just inverted.
 * Time: O(n^2), Space: O(1) extra.
 */
class Solution {
public:
    vector<vector<int>> flipAndInvertImage(vector<vector<int>>& image) {
        for (auto& row : image) {
            int i = 0, j = static_cast<int>(row.size()) - 1;
            while (i <= j) {
                int a = row[i] ^ 1, b = row[j] ^ 1;
                row[i++] = b;
                row[j--] = a;
            }
        }
        return image;
    }
};
