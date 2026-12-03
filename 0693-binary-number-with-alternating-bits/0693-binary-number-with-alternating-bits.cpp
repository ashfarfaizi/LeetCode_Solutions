/*
 * Approach: If the bits alternate, n ^ (n >> 1) is a run of all ones, i.e.
 * of the form 2^k - 1. A number x is all ones exactly when x & (x + 1) == 0.
 * Use unsigned 64-bit math so x + 1 cannot overflow.
 * Time: O(1)  Space: O(1)
 */
class Solution {
public:
    bool hasAlternatingBits(int n) {
        unsigned long long x = (unsigned long long)n ^ ((unsigned long long)n >> 1);
        return (x & (x + 1)) == 0;
    }
};
