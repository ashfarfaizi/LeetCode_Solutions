/*
 * Approach: mark queen squares on the 8x8 board, then walk outward from the
 * king in each of the 8 directions. The first queen met in a direction is
 * the only one in that direction that can attack.
 *
 * Time:  O(q + 8 * 8)
 * Space: O(1)
 */
class Solution {
public:
    vector<vector<int>> queensAttacktheKing(vector<vector<int>>& queens, vector<int>& king) {
        bool board[8][8] = {};
        for (auto& q : queens) board[q[0]][q[1]] = true;
        vector<vector<int>> result;
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;
                int r = king[0] + dr, c = king[1] + dc;
                while (r >= 0 && r < 8 && c >= 0 && c < 8) {
                    if (board[r][c]) {
                        result.push_back({r, c});
                        break;
                    }
                    r += dr;
                    c += dc;
                }
            }
        }
        return result;
    }
};
