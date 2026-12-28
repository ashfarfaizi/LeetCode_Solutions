/*
 * Approach: Count every letter of the text. "balloon" needs b, a, n once
 * and l, o twice each, so the answer is the minimum over those letters of
 * count / needed.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxNumberOfBalloons(string text) {
        int cnt[26] = {0};
        for (char c : text) cnt[c - 'a']++;
        int ans = INT_MAX;
        ans = min(ans, cnt['b' - 'a']);
        ans = min(ans, cnt['a' - 'a']);
        ans = min(ans, cnt['n' - 'a']);
        ans = min(ans, cnt['l' - 'a'] / 2);
        ans = min(ans, cnt['o' - 'a'] / 2);
        return ans;
    }
};
