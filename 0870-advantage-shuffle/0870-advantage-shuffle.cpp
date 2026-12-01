/*
 * Approach: Greedy, like Tian Ji's horse race. Sort nums1 ascending and the
 * indices of nums2 by value descending. For each nums2 value from largest
 * down, if our biggest remaining card beats it, use that card; otherwise
 * sacrifice our smallest card there.
 * Time: O(n log n)  Space: O(n)
 */
class Solution {
public:
    vector<int> advantageCount(vector<int>& nums1, vector<int>& nums2) {
        int n = nums1.size();
        sort(nums1.begin(), nums1.end());
        vector<int> idx(n);
        iota(idx.begin(), idx.end(), 0);
        sort(idx.begin(), idx.end(), [&](int a, int b) { return nums2[a] > nums2[b]; });
        vector<int> res(n);
        int lo = 0, hi = n - 1;
        for (int i : idx) {
            if (nums1[hi] > nums2[i]) res[i] = nums1[hi--];
            else res[i] = nums1[lo++];
        }
        return res;
    }
};
