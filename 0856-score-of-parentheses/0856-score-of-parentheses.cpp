/*
 * Approach: Every "()" pair contributes 2^depth, where depth is the number of
 * open parentheses enclosing it. Track the current depth while scanning and
 * add 1 << depth whenever a ')' directly closes a '('.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int scoreOfParentheses(string s) {
        int score = 0, depth = 0;
        for (int i = 0; i < (int)s.size(); ++i) {
            if (s[i] == '(') {
                ++depth;
            } else {
                --depth;
                if (s[i - 1] == '(') score += 1 << depth;
            }
        }
        return score;
    }
};
