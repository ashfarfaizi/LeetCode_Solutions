/*
 * Approach: Count only the "head" of each ship — an 'X' with no 'X' directly
 * above it or directly to its left. Since ships are straight lines that never
 * touch, every ship has exactly one such head cell.
 *
 * Time:  O(m * n)
 * Space: O(1), board is not modified
 */
class Solution {
public:
    int countBattleships(vector<vector<char>>& board) {
        int count = 0;
        for (int i = 0; i < (int)board.size(); ++i) {
            for (int j = 0; j < (int)board[i].size(); ++j) {
                if (board[i][j] != 'X') continue;
                if (i > 0 && board[i - 1][j] == 'X') continue;
                if (j > 0 && board[i][j - 1] == 'X') continue;
                ++count;
            }
        }
        return count;
    }
};
