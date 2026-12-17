/*
 * Approach: Greedy. Sort box types by units per box descending and load
 * as many of the richest boxes as still fit, until the truck is full.
 *
 * Time:  O(n log n)
 * Space: O(1) extra (sort in place)
 */
class Solution {
public:
    int maximumUnits(vector<vector<int>>& boxTypes, int truckSize) {
        sort(boxTypes.begin(), boxTypes.end(),
             [](const vector<int>& a, const vector<int>& b) { return a[1] > b[1]; });
        int units = 0;
        for (const auto& b : boxTypes) {
            if (truckSize == 0) break;
            int take = min(truckSize, b[0]);
            units += take * b[1];
            truckSize -= take;
        }
        return units;
    }
};
