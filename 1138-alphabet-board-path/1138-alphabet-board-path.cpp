/*
 * Approach: Simulation. Each letter maps to (row, col) = (k / 5, k % 5). To
 * avoid stepping off the board around 'z', always move Up and Left before
 * Down and Right: leaving 'z' must go up first, reaching 'z' must go left first.
 * Time: O(n)  Space: O(1) besides the output
 */
class Solution {
public:
    string alphabetBoardPath(string target) {
        string path;
        int r = 0, c = 0;
        for (char ch : target) {
            int nr = (ch - 'a') / 5, nc = (ch - 'a') % 5;
            if (nr < r) path.append(r - nr, 'U');
            if (nc < c) path.append(c - nc, 'L');
            if (nr > r) path.append(nr - r, 'D');
            if (nc > c) path.append(nc - c, 'R');
            path += '!';
            r = nr; c = nc;
        }
        return path;
    }
};
