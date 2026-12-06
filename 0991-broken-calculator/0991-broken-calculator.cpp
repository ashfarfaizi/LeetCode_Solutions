/*
 * Approach: Work backwards from target to startValue. The reverse operations
 * are "halve" (if even) and "add one". While target > startValue, halving is
 * always at least as good when target is even, and an odd target must be
 * incremented first. Once target <= startValue only decrements (reverse:
 * additions) remain, costing startValue - target steps.
 *
 * Time:  O(log target)
 * Space: O(1)
 */
class Solution {
public:
    int brokenCalc(int startValue, int target) {
        int steps = 0;
        while (target > startValue) {
            if (target % 2 == 0) target /= 2;
            else ++target;
            ++steps;
        }
        return steps + (startValue - target);
    }
};
