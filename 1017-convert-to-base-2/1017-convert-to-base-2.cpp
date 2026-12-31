/*
 * Approach: Repeated division by -2. At each step the remainder must be
 * 0 or 1, so take the low bit (n & 1), subtract it, and divide by -2.
 * Digits come out least significant first, so reverse at the end.
 *
 * Time:  O(log n) - the magnitude roughly halves each step.
 * Space: O(log n) - for the output string.
 */
class Solution {
public:
    string baseNeg2(int n) {
        if (n == 0) return "0";
        string res;
        long long v = n;
        while (v != 0) {
            int bit = (int)(v & 1);
            res.push_back('0' + bit);
            v = (v - bit) / -2;
        }
        reverse(res.begin(), res.end());
        return res;
    }
};
