/*
 * Approach: Track only the remainder of the repunit 1, 11, 111, ... modulo k
 * (r = (r * 10 + 1) % k). If k shares a factor with 10 no repunit can be a
 * multiple. Otherwise, by pigeonhole, a remainder of 0 appears within k steps.
 *
 * Time:  O(k)
 * Space: O(1)
 */
class Solution {
public:
    int smallestRepunitDivByK(int k) {
        if (k % 2 == 0 || k % 5 == 0) return -1;
        int r = 0;
        for (int len = 1; len <= k; ++len) {
            r = (r * 10 + 1) % k;
            if (r == 0) return len;
        }
        return -1;
    }
};
