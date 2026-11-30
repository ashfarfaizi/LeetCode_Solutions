/*
 * Approach: Two passes. Left-to-right drops ')' that have no open partner;
 * right-to-left over that result drops the surplus '(' (the unmatched ones
 * are always the rightmost opens).
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    string minRemoveToMakeValid(string s) {
        string tmp;
        int open = 0;
        for (char c : s) {
            if (c == '(') { ++open; tmp += c; }
            else if (c == ')') { if (open > 0) { --open; tmp += c; } }
            else tmp += c;
        }
        string res;
        for (int i = (int)tmp.size() - 1; i >= 0; --i) {
            if (tmp[i] == '(' && open > 0) { --open; continue; }
            res += tmp[i];
        }
        reverse(res.begin(), res.end());
        return res;
    }
};
