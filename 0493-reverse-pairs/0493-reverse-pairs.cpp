/*
 * Approach: Merge sort. Before merging two sorted halves, count for each
 * element of the left half how many right-half elements r satisfy
 * left > 2 * r using a forward-moving pointer (both halves are sorted). Then
 * merge normally. Comparisons use long long to avoid overflow of 2 * r.
 *
 * Time:  O(n log n)
 * Space: O(n) for the merge buffer
 */
class Solution {
    vector<int> buf;

    long long sortCount(vector<int>& a, int lo, int hi) {
        if (hi - lo <= 1) return 0;
        int mid = lo + (hi - lo) / 2;
        long long cnt = sortCount(a, lo, mid) + sortCount(a, mid, hi);
        int j = mid;
        for (int i = lo; i < mid; ++i) {
            while (j < hi && (long long)a[i] > 2LL * a[j]) ++j;
            cnt += j - mid;
        }
        merge(a.begin() + lo, a.begin() + mid, a.begin() + mid, a.begin() + hi, buf.begin());
        copy(buf.begin(), buf.begin() + (hi - lo), a.begin() + lo);
        return cnt;
    }

public:
    int reversePairs(vector<int>& nums) {
        buf.assign(nums.size(), 0);
        return (int)sortCount(nums, 0, (int)nums.size());
    }
};
