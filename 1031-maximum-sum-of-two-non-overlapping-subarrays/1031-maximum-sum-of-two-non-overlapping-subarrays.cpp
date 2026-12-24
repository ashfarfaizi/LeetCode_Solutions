/*
 * Approach: Prefix sums plus a sliding "best so far". For the order where
 * the L-length window comes first, sweep the end of the M-length window and
 * keep the best L-window that ends before it starts. Do the same with the
 * roles swapped and take the larger result.
 *
 * Time:  O(n) - two linear sweeps.
 * Space: O(n) - the prefix-sum array.
 */
class Solution {
public:
    int maxSumTwoNoOverlap(vector<int>& nums, int firstLen, int secondLen) {
        const int n = nums.size();
        vector<int> pre(n + 1, 0);
        for (int i = 0; i < n; ++i) pre[i + 1] = pre[i] + nums[i];
        return max(sweep(pre, firstLen, secondLen), sweep(pre, secondLen, firstLen));
    }

private:
    // Best sum with an a-length window strictly before a b-length window.
    static int sweep(const vector<int>& pre, int a, int b) {
        const int n = static_cast<int>(pre.size()) - 1;
        int bestA = INT_MIN, ans = INT_MIN;
        for (int end = a + b; end <= n; ++end) {
            int aEnd = end - b;
            bestA = max(bestA, pre[aEnd] - pre[aEnd - a]);
            ans = max(ans, bestA + pre[end] - pre[end - b]);
        }
        return ans;
    }
};
