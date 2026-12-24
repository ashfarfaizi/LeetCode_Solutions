/*
 * Approach: First compute the decoded length (it can exceed 32 bits, so use
 * 64-bit). Then walk the encoding backwards: at a digit d the tape is d
 * copies of a shorter tape, so reduce k modulo that shorter length; at a
 * letter, if k is 0 (i.e. it lands on the end) that letter is the answer,
 * otherwise shrink the length by one.
 *
 * Time:  O(n) - two passes over the encoded string.
 * Space: O(1) - only counters.
 */
class Solution {
public:
    string decodeAtIndex(string s, int k) {
        long long len = 0;
        for (char c : s) {
            if (isdigit(static_cast<unsigned char>(c))) len *= c - '0';
            else ++len;
        }
        long long kk = k;
        for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
            char c = s[i];
            kk %= len;
            if (kk == 0 && isalpha(static_cast<unsigned char>(c))) return string(1, c);
            if (isdigit(static_cast<unsigned char>(c))) len /= c - '0';
            else --len;
        }
        return "";
    }
};
