/*
 * Approach: Greedy. Count each letter, sort the counts in descending order,
 * and cap each count at one less than the previous kept count (never below
 * zero). Every unit removed by a cap is one deletion.
 *
 * Time:  O(n + 26 log 26)
 * Space: O(26)
 */
class Solution {
public:
    int minDeletions(string s) {
        array<int, 26> freq{};
        for (char ch : s) ++freq[ch - 'a'];
        sort(freq.begin(), freq.end(), greater<int>());
        int deletions = 0;
        int allowed = INT_MAX;
        for (int f : freq) {
            if (f == 0) break;
            int keep = min(f, allowed);
            deletions += f - keep;
            allowed = max(keep - 1, 0);
        }
        return deletions;
    }
};
