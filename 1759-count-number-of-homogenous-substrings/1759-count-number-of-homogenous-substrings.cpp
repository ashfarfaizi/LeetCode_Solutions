/*
 * Approach: Scan runs of identical characters. A run of length L contributes
 * L*(L+1)/2 homogenous substrings; equivalently add the current run length
 * at every position. Accumulate modulo 1e9+7.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int countHomogenous(string s) {
        const long long MOD = 1e9 + 7;
        long long total = 0, run = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            run = (i > 0 && s[i] == s[i - 1]) ? run + 1 : 1;
            total = (total + run) % MOD;
        }
        return (int)total;
    }
};
