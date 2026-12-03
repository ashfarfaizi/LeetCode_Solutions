/*
 * Approach: Two pointers over the candidate roots. Start with a = 0 and
 * b = floor(sqrt(c)); if a^2 + b^2 is too small move a up, if too big move
 * b down. Use 64-bit arithmetic so the squares never overflow.
 * Time: O(sqrt(c))  Space: O(1)
 */
class Solution {
public:
    bool judgeSquareSum(int c) {
        long long a = 0, b = (long long)sqrt((double)c);
        while (b * b > c) --b;
        while (a <= b) {
            long long s = a * a + b * b;
            if (s == c) return true;
            if (s < c) ++a;
            else --b;
        }
        return false;
    }
};
