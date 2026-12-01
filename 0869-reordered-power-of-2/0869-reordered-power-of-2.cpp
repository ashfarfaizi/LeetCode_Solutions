/*
 * Approach: Two numbers are digit-permutations of each other iff their sorted
 * digit strings match. Compare n's sorted digits against each power of two
 * up to 2^30 (all fit under the 10^9 bound). A leading-zero arrangement can
 * never match, since powers of two have no leading zero.
 * Time: O(31 * log10 n)  Space: O(1)
 */
class Solution {
    static string signature(int x) {
        string s = to_string(x);
        sort(s.begin(), s.end());
        return s;
    }
public:
    bool reorderedPowerOf2(int n) {
        string target = signature(n);
        for (int i = 0; i < 31; ++i)
            if (signature(1 << i) == target) return true;
        return false;
    }
};
