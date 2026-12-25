/*
 * Approach: Counting sort. Values are bounded (<= 1000), so count occurrences
 * of arr1, emit the values of arr2 in order using their counts, then sweep the
 * remaining counts in increasing value order.
 * Time: O(n + m + V)  Space: O(V), V = 1001
 */
class Solution {
public:
    vector<int> relativeSortArray(vector<int>& arr1, vector<int>& arr2) {
        int cnt[1001] = {};
        for (int x : arr1) ++cnt[x];
        vector<int> ans;
        ans.reserve(arr1.size());
        for (int x : arr2)
            while (cnt[x]-- > 0) ans.push_back(x);
        for (int v = 0; v <= 1000; ++v)
            while (cnt[v]-- > 0) ans.push_back(v);
        return ans;
    }
};
