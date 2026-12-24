/*
 * Approach: Find the current maximum once; kid i qualifies exactly when
 * candies[i] + extraCandies reaches that maximum.
 *
 * Time:  O(n) - one pass for the max, one for the answers.
 * Space: O(1) - aside from the returned vector.
 */
class Solution {
public:
    vector<bool> kidsWithCandies(vector<int>& candies, int extraCandies) {
        const int best = *max_element(candies.begin(), candies.end());
        vector<bool> res;
        res.reserve(candies.size());
        for (int c : candies) res.push_back(c + extraCandies >= best);
        return res;
    }
};
