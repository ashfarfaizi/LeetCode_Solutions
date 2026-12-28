/*
 * Approach: Sweep from right to left carrying the maximum seen so far
 * (starting at -1). Save the current value, write the running maximum in
 * its place, then fold the saved value into the maximum.
 * Time: O(n)  Space: O(1) extra
 */
class Solution {
public:
    vector<int> replaceElements(vector<int>& arr) {
        int best = -1;
        for (int i = (int)arr.size() - 1; i >= 0; --i) {
            int cur = arr[i];
            arr[i] = best;
            best = max(best, cur);
        }
        return arr;
    }
};
