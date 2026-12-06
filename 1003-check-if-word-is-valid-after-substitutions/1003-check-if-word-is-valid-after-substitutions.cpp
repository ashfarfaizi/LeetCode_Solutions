/*
 * Approach: Stack-based reduction. Push characters onto a string used as a
 * stack; whenever we push 'c' and the top three characters are "abc", pop
 * them. A valid word reduces to the empty string.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    bool isValid(string s) {
        string st;
        for (char ch : s) {
            st.push_back(ch);
            int m = st.size();
            if (m >= 3 && st[m - 3] == 'a' && st[m - 2] == 'b' && st[m - 1] == 'c') {
                st.resize(m - 3);
            }
        }
        return st.empty();
    }
};
