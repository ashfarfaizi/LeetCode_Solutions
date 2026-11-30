/*
 * Approach: Two indices advancing together, appending from each string while
 * characters remain.
 * Time: O(m + n)  Space: O(1) extra (besides output)
 */
class Solution {
public:
    string mergeAlternately(string word1, string word2) {
        string res;
        res.reserve(word1.size() + word2.size());
        size_t i = 0, j = 0;
        while (i < word1.size() || j < word2.size()) {
            if (i < word1.size()) res += word1[i++];
            if (j < word2.size()) res += word2[j++];
        }
        return res;
    }
};
