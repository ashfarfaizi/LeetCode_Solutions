/*
 * Approach: Simulate the instructions once. The robot stays bounded iff it
 * returns to the origin, or it ends facing a different direction than north
 * (after at most 4 repetitions the net displacement cancels out).
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool isRobotBounded(string instructions) {
        static const int dx[4] = {0, 1, 0, -1};
        static const int dy[4] = {1, 0, -1, 0};
        int x = 0, y = 0, dir = 0;  // 0 = north, clockwise order

        for (char ch : instructions) {
            if (ch == 'G') {
                x += dx[dir];
                y += dy[dir];
            } else if (ch == 'R') {
                dir = (dir + 1) % 4;
            } else {
                dir = (dir + 3) % 4;
            }
        }
        return (x == 0 && y == 0) || dir != 0;
    }
};
