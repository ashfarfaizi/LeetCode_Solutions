/*
 * Approach: Digit DP via Fibonacci. fib[k] = number of k-bit strings with no
 * two adjacent 1s. Walk n's bits from the most significant: at each set bit
 * at position k, every number that puts 0 there and anything valid below is
 * counted (fib[k]). If two set bits are adjacent in n, any further prefix
 * would contain "11", so stop. If the walk finishes, n itself is valid: +1.
 *
 * Time:  O(log n)
 * Space: O(log n) -> O(1) with a fixed 32-entry table
 */
class Solution {
public:
    int findIntegers(int n) {
        int fib[32];
        fib[0] = 1;
        fib[1] = 2;
        for (int i = 2; i < 32; ++i) fib[i] = fib[i - 1] + fib[i - 2];
        int count = 0;
        bool prevBit = false;
        for (int k = 30; k >= 0; --k) {
            if (n & (1 << k)) {
                count += fib[k];
                if (prevBit) return count;
                prevBit = true;
            } else {
                prevBit = false;
            }
        }
        return count + 1;
    }
};
