/*
 * Approach: Bit counting. Every 1 bit costs one subtraction, and every bit
 * position except the highest costs one halving. So the answer is
 * popcount(num) + (bit length - 1), or 0 when num is 0.
 *
 * Time:  O(1)
 * Space: O(1)
 */
class Solution {
public:
    int numberOfSteps(int num) {
        if (num == 0) return 0;
        int bitLength = 32 - __builtin_clz(num);
        return __builtin_popcount(num) + bitLength - 1;
    }
};
