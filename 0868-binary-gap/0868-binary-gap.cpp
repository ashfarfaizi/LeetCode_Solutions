/*
 * Approach: Scan bits from least significant upward, remembering the position
 * of the previous set bit and taking the max gap between consecutive ones.
 * Time: O(log n)  Space: O(1)
 */
class Solution {
public:
    int binaryGap(int n) {
        int last = -1, best = 0;
        for (int i = 0; n > 0; ++i, n >>= 1) {
            if (n & 1) {
                if (last >= 0) best = max(best, i - last);
                last = i;
            }
        }
        return best;
    }
};
