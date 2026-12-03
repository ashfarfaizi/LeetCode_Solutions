/*
 * Approach: Single pass tracking where the current run started. When the run
 * ends (next char differs or end of string), record [start, i] if its length
 * is at least 3.
 * Time: O(n)  Space: O(1) extra besides the output
 */
class Solution {
public:
    vector<vector<int>> largeGroupPositions(string s) {
        vector<vector<int>> res;
        int n = s.size(), start = 0;
        for (int i = 0; i < n; ++i) {
            if (i == n - 1 || s[i] != s[i + 1]) {
                if (i - start + 1 >= 3) res.push_back({start, i});
                start = i + 1;
            }
        }
        return res;
    }
};
