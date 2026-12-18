/*
 * Approach: merge words2 into one requirement vector holding, for each
 * letter, the maximum count any single word in words2 needs. A word from
 * words1 is universal iff its letter counts dominate that vector.
 * Time: O(A + B) total characters, Space: O(1) beyond the output.
 */
class Solution {
public:
    vector<string> wordSubsets(vector<string>& words1, vector<string>& words2) {
        array<int, 26> need{};
        for (const string& b : words2) {
            array<int, 26> c{};
            for (char ch : b) ++c[ch - 'a'];
            for (int i = 0; i < 26; ++i) need[i] = max(need[i], c[i]);
        }

        vector<string> res;
        for (const string& a : words1) {
            array<int, 26> c{};
            for (char ch : a) ++c[ch - 'a'];
            bool ok = true;
            for (int i = 0; i < 26 && ok; ++i) ok = c[i] >= need[i];
            if (ok) res.push_back(a);
        }
        return res;
    }
};
