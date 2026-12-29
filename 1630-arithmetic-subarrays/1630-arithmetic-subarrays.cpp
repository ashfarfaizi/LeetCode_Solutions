/*
 * Approach: For each query, find min and max of the range. If the range can
 * form an arithmetic progression, the common difference must be
 * (max - min) / (len - 1); verify with a seen[] array that every term
 * min + k*diff appears exactly once, without sorting.
 * Time: O(m * n)  Space: O(n)
 */
class Solution {
    bool check(const vector<int>& nums, int lo, int hi) {
        int len = hi - lo + 1;
        if (len <= 2) return true;
        int mn = INT_MAX, mx = INT_MIN;
        for (int i = lo; i <= hi; ++i) mn = min(mn, nums[i]), mx = max(mx, nums[i]);
        if (mn == mx) return true;
        if ((mx - mn) % (len - 1)) return false;
        int diff = (mx - mn) / (len - 1);
        vector<bool> seen(len, false);
        for (int i = lo; i <= hi; ++i) {
            int off = nums[i] - mn;
            if (off % diff) return false;
            int k = off / diff;
            if (seen[k]) return false;
            seen[k] = true;
        }
        return true;
    }
public:
    vector<bool> checkArithmeticSubarrays(vector<int>& nums, vector<int>& l, vector<int>& r) {
        vector<bool> ans;
        ans.reserve(l.size());
        for (size_t q = 0; q < l.size(); ++q) ans.push_back(check(nums, l[q], r[q]));
        return ans;
    }
};
