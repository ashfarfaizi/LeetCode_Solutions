/*
 * Approach: A string of length m has at most m substrings of any one length.
 * If n has b bits, all 2^(b-2) numbers of b-1 bits must appear, so
 * 2^(b-2) <= m and therefore n < 2^b <= 4m; larger n is impossible. Otherwise
 * collect every value of substrings starting with '1' whose value is <= n
 * (at most ~30 bits each) and check that all of 1..n were seen.
 *
 * Time:  O(m * log n)
 * Space: O(n) for the seen flags (n is bounded by the early exit).
 */
class Solution {
public:
    bool queryString(string s, int n) {
        int m = s.size();
        if ((long long)n >= 4LL * m + 4) return false;  // more values than substrings can hold
        vector<bool> seen(n + 1, false);
        int found = 0;
        for (int i = 0; i < m; ++i) {
            if (s[i] == '0') continue;
            long long v = 0;
            for (int j = i; j < m; ++j) {
                v = v * 2 + (s[j] - '0');
                if (v > n) break;
                if (!seen[v]) { seen[v] = true; ++found; }
            }
        }
        return found == n;
    }
};
