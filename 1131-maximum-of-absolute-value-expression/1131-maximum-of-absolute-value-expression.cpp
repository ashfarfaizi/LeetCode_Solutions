/*
 * Approach: Expanding the absolute values, the expression equals the maximum
 * over sign choices (p, q) in {+1, -1}^2 of f(i) - f(j) with
 * f(k) = p * arr1[k] + q * arr2[k] + k (the sign of the index term can be
 * fixed because swapping i and j covers the other case). For each of the four
 * sign pairs the best value is max(f) - min(f).
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int maxAbsValExpr(vector<int>& arr1, vector<int>& arr2) {
        int best = 0;
        for (int p : {1, -1}) {
            for (int q : {1, -1}) {
                int hi = INT_MIN, lo = INT_MAX;
                for (int k = 0; k < (int)arr1.size(); ++k) {
                    int f = p * arr1[k] + q * arr2[k] + k;
                    hi = max(hi, f);
                    lo = min(lo, f);
                }
                best = max(best, hi - lo);
            }
        }
        return best;
    }
};
