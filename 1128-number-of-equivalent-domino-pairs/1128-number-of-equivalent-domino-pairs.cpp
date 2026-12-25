/*
 * Approach: Hashing with a canonical key. Normalize each domino so the smaller
 * value comes first, encode it as 10*a + b, and for each domino add the number
 * of equal keys seen so far.
 * Time: O(n)  Space: O(1) (100 possible keys)
 */
class Solution {
public:
    int numEquivDominoPairs(vector<vector<int>>& dominoes) {
        int seen[100] = {};
        int pairs = 0;
        for (auto& d : dominoes) {
            int a = min(d[0], d[1]), b = max(d[0], d[1]);
            pairs += seen[a * 10 + b]++;
        }
        return pairs;
    }
};
