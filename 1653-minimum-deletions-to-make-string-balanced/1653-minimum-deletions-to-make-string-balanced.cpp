/*
 * Approach: One-pass DP. Track the number of 'b's seen so far and the
 * minimum deletions to keep the prefix balanced. On an 'a', either delete it
 * (dp + 1) or delete every earlier 'b' (bCount); take the smaller.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int minimumDeletions(string s) {
        int dp = 0, bCount = 0;
        for (char c : s) {
            if (c == 'b') ++bCount;
            else dp = min(dp + 1, bCount);
        }
        return dp;
    }
};
