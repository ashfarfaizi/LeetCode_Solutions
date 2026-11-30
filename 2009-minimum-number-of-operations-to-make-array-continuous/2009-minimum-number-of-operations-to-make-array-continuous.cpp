/*
 * Approach: Sort and deduplicate. For each unique value as the window start,
 * the target range is [v, v + n - 1]; count how many unique values already
 * fall inside with a sliding pointer. Everything else must be replaced.
 * Time: O(n log n)  Space: O(n)
 */
class Solution {
public:
    int minOperations(vector<int>& nums) {
        int n = (int)nums.size();
        vector<int> u(nums);
        sort(u.begin(), u.end());
        u.erase(unique(u.begin(), u.end()), u.end());
        int best = n, j = 0;
        for (int i = 0; i < (int)u.size(); ++i) {
            long long limit = (long long)u[i] + n - 1;
            while (j < (int)u.size() && u[j] <= limit) ++j;
            best = min(best, n - (j - i));
        }
        return best;
    }
};
