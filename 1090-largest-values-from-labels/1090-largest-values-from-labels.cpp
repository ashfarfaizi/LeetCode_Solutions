/*
 * Approach: Greedy. Sort items by value descending and take each one whose
 * label has not reached useLimit yet, stopping after numWanted picks. Taking a
 * larger value first never hurts, since every constraint counts items, not
 * values.
 *
 * Time:  O(n log n)
 * Space: O(n)
 */
class Solution {
public:
    int largestValsFromLabels(vector<int>& values, vector<int>& labels, int numWanted, int useLimit) {
        int n = values.size();
        vector<int> idx(n);
        iota(idx.begin(), idx.end(), 0);
        sort(idx.begin(), idx.end(), [&](int a, int b) { return values[a] > values[b]; });
        unordered_map<int, int> used;
        int sum = 0, taken = 0;
        for (int i : idx) {
            if (taken == numWanted) break;
            if (used[labels[i]] == useLimit) continue;
            ++used[labels[i]];
            sum += values[i];
            ++taken;
        }
        return sum;
    }
};
