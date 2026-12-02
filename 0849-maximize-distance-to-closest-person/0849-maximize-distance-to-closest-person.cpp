/*
 * Approach: One pass tracking the index of the previous occupied seat. A gap
 * at the left edge (before the first person) or the right edge (after the
 * last) is worth its full length; an interior gap between two people is worth
 * half its width, rounded down.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxDistToClosest(vector<int>& seats) {
        int n = seats.size(), prev = -1, best = 0;
        for (int i = 0; i < n; ++i) {
            if (!seats[i]) continue;
            best = max(best, prev < 0 ? i : (i - prev) / 2);
            prev = i;
        }
        return max(best, n - 1 - prev);
    }
};
