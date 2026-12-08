/*
 * Approach: map each letter to its rank in the alien order, then check every
 * adjacent pair of words: the first differing letter decides the order, and if
 * one word is a prefix of the other the shorter must come first.
 *
 * Time:  O(total characters)
 * Space: O(1)  (26-entry rank table)
 */
class Solution {
public:
    bool isAlienSorted(vector<string>& words, string order) {
        int rank[26];
        for (int i = 0; i < 26; ++i) rank[order[i] - 'a'] = i;
        for (size_t w = 1; w < words.size(); ++w) {
            const string& a = words[w - 1];
            const string& b = words[w];
            size_t n = min(a.size(), b.size());
            size_t i = 0;
            while (i < n && a[i] == b[i]) ++i;
            if (i == n) {
                if (a.size() > b.size()) return false;
            } else if (rank[a[i] - 'a'] > rank[b[i] - 'a']) {
                return false;
            }
        }
        return true;
    }
};
