/*
 * Approach: Count letters in `chars` once. For each word, count its letters
 * and check every count fits within the pool; if so add its length.
 * Time: O(total letters)  Space: O(26)
 */
class Solution {
public:
    int countCharacters(vector<string>& words, string chars) {
        array<int, 26> pool{};
        for (char c : chars) pool[c - 'a']++;
        int total = 0;
        for (const string& w : words) {
            array<int, 26> need{};
            bool ok = true;
            for (char c : w) {
                if (++need[c - 'a'] > pool[c - 'a']) { ok = false; break; }
            }
            if (ok) total += w.size();
        }
        return total;
    }
};
