/*
 * Approach: Digit DP over the prefix values. state[i] is 0 if i contains an
 * invalid digit, 1 if it is valid but rotates to itself, 2 if it is valid
 * and changes. state[i] combines state[i / 10] with the class of i % 10.
 *
 * Time:  O(n) - each value is classified in O(1) from a smaller one.
 * Space: O(n) - the state table.
 */
class Solution {
public:
    int rotatedDigits(int n) {
        // 0 = invalid, 1 = same, 2 = different
        static constexpr int cls[10] = {1, 1, 2, 0, 0, 2, 2, 0, 1, 2};
        vector<int> state(n + 1, 0);
        int count = 0;
        for (int i = 0; i <= n; ++i) {
            if (i < 10) {
                state[i] = cls[i];
            } else {
                int hi = state[i / 10], lo = cls[i % 10];
                state[i] = (hi == 0 || lo == 0) ? 0 : max(hi, lo);
            }
            if (i > 0 && state[i] == 2) ++count;
        }
        return count;
    }
};
