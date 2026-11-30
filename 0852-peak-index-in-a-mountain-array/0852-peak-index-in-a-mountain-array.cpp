/*
 * Approach: Binary search on the slope. If arr[mid] < arr[mid+1] we are on the
 * ascending side so the peak is to the right; otherwise it is at mid or left.
 * Time: O(log n)  Space: O(1)
 */
class Solution {
public:
    int peakIndexInMountainArray(vector<int>& arr) {
        int lo = 0, hi = (int)arr.size() - 1;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (arr[mid] < arr[mid + 1]) lo = mid + 1;
            else hi = mid;
        }
        return lo;
    }
};
