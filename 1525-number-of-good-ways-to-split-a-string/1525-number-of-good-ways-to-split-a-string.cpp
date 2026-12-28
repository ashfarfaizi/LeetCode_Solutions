/*
 * Approach: Count letters of the whole string as the right side. Move
 * characters one by one into the left side, updating the number of
 * distinct letters on each side, and count positions where they match.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int numSplits(string s) {
        int left[26] = {0}, right[26] = {0};
        int dl = 0, dr = 0;
        for (char c : s) if (right[c - 'a']++ == 0) ++dr;
        int good = 0;
        for (size_t i = 0; i + 1 < s.size(); ++i) {
            int c = s[i] - 'a';
            if (left[c]++ == 0) ++dl;
            if (--right[c] == 0) --dr;
            if (dl == dr) ++good;
        }
        return good;
    }
};
