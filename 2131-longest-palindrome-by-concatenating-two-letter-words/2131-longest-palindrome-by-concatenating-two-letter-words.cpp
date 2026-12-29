/*
 * Approach: Hashing with a 26x26 count table. A word "ab" pairs with "ba" for
 * 4 characters (one on each side). Words "aa" pair with themselves; if any
 * "aa" word is left unpaired, one can sit in the centre for 2 more.
 * Time: O(n)  Space: O(26 * 26)
 */
class Solution {
public:
    int longestPalindrome(vector<string>& words) {
        int cnt[26][26] = {};
        for (auto& w : words) ++cnt[w[0] - 'a'][w[1] - 'a'];
        int len = 0;
        bool centre = false;
        for (int a = 0; a < 26; ++a) {
            len += (cnt[a][a] / 2) * 4;
            if (cnt[a][a] % 2) centre = true;
            for (int b = a + 1; b < 26; ++b)
                len += min(cnt[a][b], cnt[b][a]) * 4;
        }
        return len + (centre ? 2 : 0);
    }
};
