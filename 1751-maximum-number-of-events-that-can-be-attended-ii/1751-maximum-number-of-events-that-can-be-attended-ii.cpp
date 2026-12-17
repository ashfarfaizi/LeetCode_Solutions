/*
 * Approach: Sort events by start day. dp[j][i] = best value using at most
 * j events chosen from events[i..]. Either skip event i, or take it and
 * jump (binary search) to the first event starting after its end day.
 * Filled bottom-up from the last event.
 *
 * Time:  O(n log n + n * k)
 * Space: O(n * k)
 */
class Solution {
public:
    int maxValue(vector<vector<int>>& events, int k) {
        sort(events.begin(), events.end());
        int n = events.size();
        vector<int> nxt(n);
        for (int i = 0; i < n; ++i) {
            int lo = i + 1, hi = n;
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                if (events[mid][0] > events[i][1]) hi = mid;
                else lo = mid + 1;
            }
            nxt[i] = lo;
        }
        vector<vector<int>> dp(k + 1, vector<int>(n + 1, 0));
        for (int j = 1; j <= k; ++j) {
            for (int i = n - 1; i >= 0; --i) {
                dp[j][i] = max(dp[j][i + 1], events[i][2] + dp[j - 1][nxt[i]]);
            }
        }
        return dp[k][0];
    }
};
