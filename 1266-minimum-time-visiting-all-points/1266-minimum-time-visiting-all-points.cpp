/*
 * Approach: With diagonal moves allowed, going from one point to the next
 * takes max(|dx|, |dy|) seconds (Chebyshev distance). Sum it over
 * consecutive pairs.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int minTimeToVisitAllPoints(vector<vector<int>>& points) {
        int total = 0;
        for (size_t i = 1; i < points.size(); ++i) {
            int dx = abs(points[i][0] - points[i - 1][0]);
            int dy = abs(points[i][1] - points[i - 1][1]);
            total += max(dx, dy);
        }
        return total;
    }
};
