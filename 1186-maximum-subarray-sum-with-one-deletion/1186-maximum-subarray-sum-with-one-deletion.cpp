/*
 * Approach: Kadane's algorithm with two states for subarrays ending at i:
 *   keep = best sum with no deletion,
 *   del  = best sum with exactly one deletion.
 * del extends a previous deleted subarray with arr[i], or deletes arr[i] from
 * the best no-deletion subarray ending at i - 1 (which is non-empty).
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int maximumSum(vector<int>& arr) {
        int keep = arr[0];
        int del = INT_MIN / 2;  // no valid one-deletion subarray yet
        int best = arr[0];
        for (size_t i = 1; i < arr.size(); ++i) {
            del = max(del + arr[i], keep);
            keep = max(keep + arr[i], arr[i]);
            best = max({best, keep, del});
        }
        return best;
    }
};
