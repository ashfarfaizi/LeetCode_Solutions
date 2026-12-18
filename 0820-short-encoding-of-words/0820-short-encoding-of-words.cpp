/*
 * Approach: a word needs its own "word#" segment only if it is not a
 * suffix of another word. Put all words in a set and erase every proper
 * suffix of every word; the survivors contribute len + 1 each.
 * Time: O(sum of len^2), Space: O(total length).
 */
class Solution {
public:
    int minimumLengthEncoding(vector<string>& words) {
        unordered_set<string> keep(words.begin(), words.end());
        for (const string& w : words)
            for (size_t k = 1; k < w.size(); ++k)
                keep.erase(w.substr(k));

        int total = 0;
        for (const string& w : keep) total += w.size() + 1;
        return total;
    }
};
