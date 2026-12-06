/*
 * Approach: Sort the array; the minimum absolute difference must occur
 * between adjacent elements. One pass finds the minimum gap, a second pass
 * collects every adjacent pair with that gap (already in ascending order).
 *
 * Time:  O(n log n)
 * Space: O(1) extra, excluding the output and sort.
 */
class Solution {
public:
    vector<vector<int>> minimumAbsDifference(vector<int>& arr) {
        sort(arr.begin(), arr.end());
        int best = INT_MAX;
        for (size_t i = 1; i < arr.size(); ++i)
            best = min(best, arr[i] - arr[i - 1]);

        vector<vector<int>> result;
        for (size_t i = 1; i < arr.size(); ++i)
            if (arr[i] - arr[i - 1] == best)
                result.push_back({arr[i - 1], arr[i]});
        return result;
    }
};
