/*
 * Approach: Reversing length-2 subarrays is an adjacent swap, and adjacent
 * swaps can produce any permutation. So arr can be turned into target iff
 * both arrays contain the same multiset of values. Count occurrences of
 * each value (values are in [1, 1000]) and compare.
 *
 * Time:  O(n)
 * Space: O(1)  - fixed-size counting array.
 */
class Solution {
public:
    bool canBeEqual(vector<int>& target, vector<int>& arr) {
        if (target.size() != arr.size()) return false;
        array<int, 1001> cnt{};
        for (size_t i = 0; i < arr.size(); ++i) {
            ++cnt[target[i]];
            --cnt[arr[i]];
        }
        for (int c : cnt)
            if (c != 0) return false;
        return true;
    }
};
