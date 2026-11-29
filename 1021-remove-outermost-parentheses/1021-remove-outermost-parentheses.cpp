/*
 * Approach: track nesting depth. Keep a '(' only if depth was already > 0
 * before it, and a ')' only if depth stays > 0 after it.
 * Time: O(n)   Space: O(n) for the output
 */
class Solution {
public:
    string removeOuterParentheses(string s) {
        string out;
        int depth = 0;
        for (char c : s) {
            if (c == '(') {
                if (depth++ > 0) out += c;
            } else {
                if (--depth > 0) out += c;
            }
        }
        return out;
    }
};
