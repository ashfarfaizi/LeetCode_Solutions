/*
 * Approach: moves can permute even positions and odd positions freely, so a
 * string's class is fully described by the letter counts at even indices
 * plus the letter counts at odd indices. Build that 52-number signature for
 * each word and count distinct signatures.
 * Time: O(total length), Space: O(number of words).
 */
class Solution {
public:
    int numSpecialEquivGroups(vector<string>& words) {
        set<array<int, 52>> groups;
        for (const string& w : words) {
            array<int, 52> sig{};
            for (size_t i = 0; i < w.size(); ++i)
                ++sig[(i % 2) * 26 + (w[i] - 'a')];
            groups.insert(sig);
        }
        return groups.size();
    }
};
