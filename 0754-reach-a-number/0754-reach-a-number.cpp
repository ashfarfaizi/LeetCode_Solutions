/*
 * Approach: Math. By symmetry we can use |target|. Keep taking steps
 * 1, 2, ..., k until the sum S >= target and (S - target) is even: flipping
 * the direction of step x lowers the sum by 2x, so any even surplus up to
 * 2*S can be cancelled by flipping a suitable subset of steps.
 *
 * Time:  O(sqrt(target))
 * Space: O(1)
 */
class Solution {
public:
    int reachNumber(int target) {
        long long t = llabs((long long)target);
        long long sum = 0;
        int k = 0;
        while (sum < t || (sum - t) % 2 != 0) {
            ++k;
            sum += k;
        }
        return k;
    }
};
