/*
 * Approach: Heights are at most 100, so counting-sort them and walk the
 * expected order alongside the original array, counting mismatches.
 * Time: O(n + 100)  Space: O(100)
 */
class Solution {
public:
    int heightChecker(vector<int>& heights) {
        int cnt[101] = {0};
        for (int h : heights) ++cnt[h];
        int mismatches = 0, cur = 1;
        for (int h : heights) {
            while (cnt[cur] == 0) ++cur;
            if (h != cur) ++mismatches;
            --cnt[cur];
        }
        return mismatches;
    }
};
