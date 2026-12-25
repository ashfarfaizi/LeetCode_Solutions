/*
 * Approach: Cross product. The three points form a boomerang exactly when the
 * area of the triangle they span is non-zero, i.e. the cross product of the
 * vectors p0->p1 and p0->p2 is non-zero (this also rules out repeated points).
 * Time: O(1)  Space: O(1)
 */
class Solution {
public:
    bool isBoomerang(vector<vector<int>>& p) {
        int dx1 = p[1][0] - p[0][0], dy1 = p[1][1] - p[0][1];
        int dx2 = p[2][0] - p[0][0], dy2 = p[2][1] - p[0][1];
        return dx1 * dy2 != dx2 * dy1;
    }
};
