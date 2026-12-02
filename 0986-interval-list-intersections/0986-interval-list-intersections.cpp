/*
 * Approach: Two pointers, one per list. The overlap of the current pair is
 * [max(starts), min(ends)] when that range is non-empty. Then advance the
 * pointer whose interval ends first, since it cannot overlap anything later.
 * Time: O(m + n)  Space: O(1) besides the output
 */
class Solution {
public:
    vector<vector<int>> intervalIntersection(vector<vector<int>>& firstList,
                                             vector<vector<int>>& secondList) {
        vector<vector<int>> result;
        size_t i = 0, j = 0;
        while (i < firstList.size() && j < secondList.size()) {
            int lo = max(firstList[i][0], secondList[j][0]);
            int hi = min(firstList[i][1], secondList[j][1]);
            if (lo <= hi) result.push_back({lo, hi});
            if (firstList[i][1] < secondList[j][1]) ++i;
            else ++j;
        }
        return result;
    }
};
