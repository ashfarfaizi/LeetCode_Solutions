/*
 * Approach: Greedy from the right. Find the rightmost index i with
 * arr[i] > arr[i+1]; if none, the array is already the smallest. Among the
 * elements to the right of i, pick the largest value that is smaller than
 * arr[i], choosing its leftmost occurrence among duplicates, and swap.
 *
 * Time:  O(n) - two linear scans.
 * Space: O(1).
 */
class Solution {
public:
    vector<int> prevPermOpt1(vector<int>& arr) {
        int n = arr.size();
        int i = n - 2;
        while (i >= 0 && arr[i] <= arr[i + 1]) --i;
        if (i < 0) return arr;

        int j = n - 1;
        while (arr[j] >= arr[i]) --j;
        while (j - 1 > i && arr[j - 1] == arr[j]) --j;
        swap(arr[i], arr[j]);
        return arr;
    }
};
