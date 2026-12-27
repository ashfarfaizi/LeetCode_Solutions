/*
 * Approach: Build prefix XORs px[i] = arr[0] ^ ... ^ arr[i-1]. Since XOR is
 * its own inverse, the XOR of arr[l..r] is px[r+1] ^ px[l].
 * Time: O(n + q)  Space: O(n)
 */
class Solution {
public:
    vector<int> xorQueries(vector<int>& arr, vector<vector<int>>& queries) {
        int n = arr.size();
        vector<int> px(n + 1, 0);
        for (int i = 0; i < n; ++i) px[i + 1] = px[i] ^ arr[i];
        vector<int> ans;
        ans.reserve(queries.size());
        for (const auto& q : queries) ans.push_back(px[q[1] + 1] ^ px[q[0]]);
        return ans;
    }
};
