/*
 * Approach: lengths must match. If the strings are equal, a swap is possible
 * without changing s only when some character repeats. Otherwise there must be
 * exactly two mismatching positions whose characters are crosswise equal.
 *
 * Time:  O(n)
 * Space: O(1)  (26-letter counter)
 */
class Solution {
public:
    bool buddyStrings(string s, string goal) {
        if (s.size() != goal.size()) return false;
        if (s == goal) {
            int seen[26] = {0};
            for (char c : s)
                if (++seen[c - 'a'] > 1) return true;
            return false;
        }
        vector<int> diff;
        for (int i = 0; i < (int)s.size(); ++i) {
            if (s[i] != goal[i]) {
                diff.push_back(i);
                if (diff.size() > 2) return false;
            }
        }
        return diff.size() == 2 && s[diff[0]] == goal[diff[1]] && s[diff[1]] == goal[diff[0]];
    }
};
