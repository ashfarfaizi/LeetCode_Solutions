/*
 * Approach: Sliding window over per-index costs |s[i]-t[i]|. Grow the right
 * end, and shrink from the left while the window's cost exceeds maxCost.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int equalSubstring(string s, string t, int maxCost) {
        int best = 0, cost = 0, left = 0;
        for (int right = 0; right < (int)s.size(); ++right) {
            cost += abs(s[right] - t[right]);
            while (cost > maxCost) {
                cost -= abs(s[left] - t[left]);
                ++left;
            }
            best = max(best, right - left + 1);
        }
        return best;
    }
};
