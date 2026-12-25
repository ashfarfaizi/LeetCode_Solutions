/*
 * Approach: Monotonic stack (same as #316). Record the last index of every
 * letter. Scan left to right; skip letters already on the stack, otherwise pop
 * larger letters from the top while they still appear later, then push.
 * Time: O(n)  Space: O(1) (alphabet-sized stack)
 */
class Solution {
public:
    string smallestSubsequence(string s) {
        int last[26] = {};
        for (int i = 0; i < (int)s.size(); ++i) last[s[i] - 'a'] = i;
        bool used[26] = {};
        string st;
        for (int i = 0; i < (int)s.size(); ++i) {
            char c = s[i];
            if (used[c - 'a']) continue;
            while (!st.empty() && st.back() > c && last[st.back() - 'a'] > i) {
                used[st.back() - 'a'] = false;
                st.pop_back();
            }
            st.push_back(c);
            used[c - 'a'] = true;
        }
        return st;
    }
};
