/*
 * Approach: Greedy from the right. Start with n 'a's (value n) and spread
 * the remaining k - n over the positions from the end, adding up to 25 to
 * each, so the large letters sit as far right as possible.
 *
 * Time:  O(n)
 * Space: O(1) besides the output
 */
class Solution {
public:
    string getSmallestString(int n, int k) {
        string s(n, 'a');
        int extra = k - n;
        for (int i = n - 1; i >= 0 && extra > 0; --i) {
            int add = min(extra, 25);
            s[i] = char('a' + add);
            extra -= add;
        }
        return s;
    }
};
