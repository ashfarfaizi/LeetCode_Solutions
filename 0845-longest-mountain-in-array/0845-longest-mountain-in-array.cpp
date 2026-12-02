/*
 * Approach: Single pass. From each candidate base, climb while strictly
 * increasing, then descend while strictly decreasing. If both an up-slope and
 * a down-slope were seen, record the length. Restart from where the descent
 * ended (flat steps are skipped), so every index is visited O(1) times.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int longestMountain(vector<int>& arr) {
        int n = arr.size(), best = 0, i = 0;
        while (i + 1 < n) {
            int start = i;
            while (i + 1 < n && arr[i] < arr[i + 1]) ++i;
            int peak = i;
            while (i + 1 < n && arr[i] > arr[i + 1]) ++i;
            if (peak > start && i > peak) best = max(best, i - start + 1);
            if (i == start) ++i;  // flat step: no progress was made
        }
        return best;
    }
};
