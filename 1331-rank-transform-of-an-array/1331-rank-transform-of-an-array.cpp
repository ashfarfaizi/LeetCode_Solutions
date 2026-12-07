/*
 * Approach: Copy the array, sort it and drop duplicates. The rank of a value
 * is then its 1-based index in the deduplicated sorted copy, found with
 * binary search (lower_bound).
 *
 * Time:  O(n log n)
 * Space: O(n) for the sorted copy.
 */
class Solution {
public:
    vector<int> arrayRankTransform(vector<int>& arr) {
        vector<int> sorted(arr);
        sort(sorted.begin(), sorted.end());
        sorted.erase(unique(sorted.begin(), sorted.end()), sorted.end());

        vector<int> ranks;
        ranks.reserve(arr.size());
        for (int x : arr)
            ranks.push_back(int(lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin()) + 1);
        return ranks;
    }
};
