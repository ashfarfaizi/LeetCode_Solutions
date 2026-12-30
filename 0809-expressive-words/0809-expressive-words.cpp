/*
 * Approach: Compress s and each query word into runs of (char, count) using
 * two pointers. A word can be stretched into s when every pair of runs has
 * the same char and either the counts match or s's run is at least 3 long
 * and no shorter than the word's run.
 * Time: O(total length of all strings), Space: O(1)
 */
class Solution {
public:
    int expressiveWords(string s, vector<string>& words) {
        int count = 0;
        for (const string& w : words)
            if (stretchy(s, w)) ++count;
        return count;
    }

private:
    bool stretchy(const string& s, const string& w) {
        int i = 0, j = 0, n = s.size(), m = w.size();
        while (i < n && j < m) {
            if (s[i] != w[j]) return false;
            char c = s[i];
            int a = i, b = j;
            while (i < n && s[i] == c) ++i;
            while (j < m && w[j] == c) ++j;
            int lenS = i - a, lenW = j - b;
            if (lenS < lenW) return false;
            if (lenS != lenW && lenS < 3) return false;
        }
        return i == n && j == m;
    }
};
