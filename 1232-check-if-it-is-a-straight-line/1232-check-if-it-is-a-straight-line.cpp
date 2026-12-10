/*
 * Approach: take the direction vector of the first two points and check that
 * every other point's offset from the first point is parallel to it using
 * the 2D cross product, which avoids division and slope edge cases.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool checkStraightLine(vector<vector<int>>& coordinates) {
        long long dx = coordinates[1][0] - coordinates[0][0];
        long long dy = coordinates[1][1] - coordinates[0][1];
        for (size_t i = 2; i < coordinates.size(); ++i) {
            long long ex = coordinates[i][0] - coordinates[0][0];
            long long ey = coordinates[i][1] - coordinates[0][1];
            if (dx * ey != dy * ex) return false;
        }
        return true;
    }
};
