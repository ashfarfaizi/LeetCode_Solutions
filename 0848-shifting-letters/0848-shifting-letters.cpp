/*
 * Approach: Letter i is shifted by shifts[i] + shifts[i+1] + ... + shifts[n-1].
 * Walk from the right keeping a running suffix sum modulo 26 and apply it.
 * Time: O(n)  Space: O(1) extra
 */
class Solution {
public:
    string shiftingLetters(string s, vector<int>& shifts) {
        long long total = 0;
        for (int i = (int)s.size() - 1; i >= 0; --i) {
            total = (total + shifts[i]) % 26;
            s[i] = char('a' + (s[i] - 'a' + total) % 26);
        }
        return s;
    }
};
