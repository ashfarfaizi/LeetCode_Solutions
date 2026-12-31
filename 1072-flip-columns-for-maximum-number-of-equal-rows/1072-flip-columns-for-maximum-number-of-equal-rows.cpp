/*
 * Approach: Two rows can become uniform together exactly when they are
 * equal or bitwise complements. Normalize each row so it starts with 0
 * (XOR every bit with the first bit), then count identical normalized
 * patterns with a hash map; the largest group is the answer.
 *
 * Time:  O(m * n) - each cell is read once, plus hashing the row keys.
 * Space: O(m * n) - the stored keys.
 */
class Solution {
public:
    int maxEqualRowsAfterFlips(vector<vector<int>>& matrix) {
        unordered_map<string, int> groups;
        int best = 0;
        for (const auto& row : matrix) {
            string key(row.size(), '0');
            for (size_t j = 0; j < row.size(); ++j)
                key[j] = char('0' + (row[j] ^ row[0]));
            best = max(best, ++groups[key]);
        }
        return best;
    }
};
