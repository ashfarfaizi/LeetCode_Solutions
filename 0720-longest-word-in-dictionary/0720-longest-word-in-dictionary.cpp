/*
 * Approach: Sort the words so shorter words (and, among equal lengths, the
 * lexicographically smaller ones) come first. A word is buildable when the
 * word without its last letter is already known to be buildable (the empty
 * prefix counts). Keep the longest buildable word; ties keep the first seen,
 * which is the smallest thanks to the sort order.
 *
 * Time:  O(sum of L * log n) for sorting plus O(sum of L) hashing
 * Space: O(sum of L) for the set of buildable words
 */
class Solution {
public:
    string longestWord(vector<string>& words) {
        sort(words.begin(), words.end());
        unordered_set<string> built{""};
        string best;
        for (const string& w : words) {
            if (!built.count(w.substr(0, w.size() - 1))) continue;
            built.insert(w);
            if (w.size() > best.size()) best = w;
        }
        return best;
    }
};
