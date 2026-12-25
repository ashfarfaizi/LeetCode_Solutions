/*
 * Approach: Kadane on at most two copies. A best subarray either fits in two
 * concatenated copies, or (when the total sum is positive) is the best of two
 * copies plus (k - 2) full middle copies. Empty subarray gives a floor of 0.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int kConcatenationMaxSum(vector<int>& arr, int k) {
        const long long MOD = 1e9 + 7;
        long long total = 0;
        for (int x : arr) total += x;
        int n = arr.size(), reps = min(k, 2);
        long long best = 0, cur = 0;
        for (int i = 0; i < n * reps; ++i) {
            cur = max(cur + arr[i % n], (long long)arr[i % n]);
            best = max(best, cur);
        }
        if (k > 2 && total > 0) best += (long long)(k - 2) * total;
        return best % MOD;
    }
};
