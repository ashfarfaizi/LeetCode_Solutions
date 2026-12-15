/*
 * Approach: Numbers are below 2^20, so a set-bit count is at most 20. The
 * primes up to 20 are {2,3,5,7,11,13,17,19}; encode them as a bitmask and
 * test (mask >> popcount(n)) & 1 for each n in the range.
 *
 * Time:  O(right - left)
 * Space: O(1)
 */
class Solution {
public:
    int countPrimeSetBits(int left, int right) {
        const int primeMask = (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) |
                              (1 << 11) | (1 << 13) | (1 << 17) | (1 << 19);
        int count = 0;
        for (int n = left; n <= right; ++n)
            count += (primeMask >> __builtin_popcount(n)) & 1;
        return count;
    }
};
