/*
 * Approach: Treat the answer as a stack of characters. Push each character of
 * s; whenever the top |part| characters spell part, pop them. Deleting the
 * leftmost match first is equivalent, because a match can only complete at
 * the character just pushed.
 *
 * Time:  O(n * m) - each push may compare up to m = |part| characters.
 * Space: O(n)     - the result buffer.
 */
class Solution {
public:
    string removeOccurrences(string s, string part) {
        string st;
        const size_t m = part.size();
        for (char c : s) {
            st.push_back(c);
            if (st.size() >= m && st.compare(st.size() - m, m, part) == 0)
                st.erase(st.size() - m);
        }
        return st;
    }
};
