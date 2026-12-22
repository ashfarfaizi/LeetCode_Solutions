/*
 * Approach: Two pointers. Both arrays are non-increasing. For each i in
 * nums1, advance j in nums2 as long as nums2[j] >= nums1[i]; the last valid
 * j gives the farthest partner. Because nums1 only gets smaller, j never
 * needs to move back, so both pointers sweep forward once.
 *
 * Time:  O(n + m)
 * Space: O(1)
 */
class Solution {
public:
    int maxDistance(vector<int>& nums1, vector<int>& nums2) {
        int n = nums1.size(), m = nums2.size();
        int ans = 0, j = 0;
        for (int i = 0; i < n; ++i) {
            if (j < i) j = i;
            while (j < m && nums2[j] >= nums1[i]) ++j;
            // j is now one past the last valid index for this i
            if (j - 1 >= i) ans = max(ans, j - 1 - i);
        }
        return ans;
    }
};
