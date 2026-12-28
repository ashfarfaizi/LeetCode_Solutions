/*
 * Approach: Walk the string tracking the length of the current run of
 * equal characters; reset to 1 when the character changes and keep the
 * maximum run length.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxPower(string s) {
        int best = 1, run = 1;
        for (size_t i = 1; i < s.size(); ++i) {
            run = (s[i] == s[i - 1]) ? run + 1 : 1;
            best = max(best, run);
        }
        return best;
    }
};
