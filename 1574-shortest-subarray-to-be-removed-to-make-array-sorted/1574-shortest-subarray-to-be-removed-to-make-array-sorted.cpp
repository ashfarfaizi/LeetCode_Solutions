/*
 * Approach: Find the longest non-decreasing prefix [0..l] and suffix
 * [r..n-1]. Removing everything after the prefix or before the suffix are
 * candidates. Then two-pointer merge: for each i in the prefix, advance j
 * in the suffix until arr[j] >= arr[i]; removing (i, j) exclusive works.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int findLengthOfShortestSubarray(vector<int>& arr) {
        int n = arr.size();
        int l = 0;
        while (l + 1 < n && arr[l] <= arr[l + 1]) ++l;
        if (l == n - 1) return 0;
        int r = n - 1;
        while (r > 0 && arr[r - 1] <= arr[r]) --r;
        int ans = min(n - l - 1, r);
        for (int i = 0, j = r; i <= l && j < n; ) {
            if (arr[i] <= arr[j]) {
                ans = min(ans, j - i - 1);
                ++i;
            } else {
                ++j;
            }
        }
        return ans;
    }
};
