/*
 * Approach: Count all ones first. Then sweep the split point from left to
 * right (keeping both halves non-empty), maintaining zeros seen on the left
 * and ones remaining on the right; the score is their sum.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int maxScore(string s) {
        int onesRight = int(count(s.begin(), s.end(), '1'));
        int zerosLeft = 0, best = 0;
        for (size_t i = 0; i + 1 < s.size(); ++i) {
            if (s[i] == '0') ++zerosLeft;
            else --onesRight;
            best = max(best, zerosLeft + onesRight);
        }
        return best;
    }
};
