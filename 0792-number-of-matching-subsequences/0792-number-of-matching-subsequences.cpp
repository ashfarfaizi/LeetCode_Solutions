/*
 * Approach: Bucket words by the next character they are waiting for. Scan s
 * once; for each character c, take every word pointer waiting on c, advance
 * it, and either count it (fully matched) or move it to the bucket of its
 * next needed character.
 * Time: O(|s| + sum of word lengths)  Space: O(number of words)
 */
class Solution {
public:
    int numMatchingSubseq(string s, vector<string>& words) {
        vector<vector<pair<int, int>>> waiting(26);  // (word index, position)
        for (int i = 0; i < (int)words.size(); ++i)
            waiting[words[i][0] - 'a'].push_back({i, 0});
        int count = 0;
        for (char c : s) {
            auto bucket = std::move(waiting[c - 'a']);
            waiting[c - 'a'].clear();
            for (auto [w, pos] : bucket) {
                if (++pos == (int)words[w].size()) ++count;
                else waiting[words[w][pos] - 'a'].push_back({w, pos});
            }
        }
        return count;
    }
};
