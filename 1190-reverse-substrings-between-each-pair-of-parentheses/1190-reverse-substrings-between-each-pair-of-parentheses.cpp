/*
 * Approach: Wormhole traversal. Pre-pair every '(' with its ')'. Walk the
 * string; on hitting a bracket, jump to its partner and flip the direction
 * of travel. Letters are emitted in exactly the fully-reversed order.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    string reverseParentheses(string s) {
        int n = s.size();
        vector<int> pair(n), st;
        for (int i = 0; i < n; ++i) {
            if (s[i] == '(') st.push_back(i);
            else if (s[i] == ')') {
                int j = st.back();
                st.pop_back();
                pair[i] = j;
                pair[j] = i;
            }
        }
        string out;
        for (int i = 0, dir = 1; i < n; i += dir) {
            if (s[i] == '(' || s[i] == ')') {
                i = pair[i];
                dir = -dir;
            } else {
                out += s[i];
            }
        }
        return out;
    }
};
