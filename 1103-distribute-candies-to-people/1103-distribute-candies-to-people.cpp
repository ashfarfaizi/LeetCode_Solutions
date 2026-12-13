/*
 * Approach: Simulate the hand-outs. The amount grows by one each step, so the
 * number of steps is only about sqrt(2 * candies); the final step gives
 * min(remaining, next amount).
 *
 * Time:  O(sqrt(candies) + num_people)
 * Space: O(num_people) for the answer
 */
class Solution {
public:
    vector<int> distributeCandies(int candies, int num_people) {
        vector<int> res(num_people, 0);
        for (int give = 1; candies > 0; ++give) {
            int amount = min(candies, give);
            res[(give - 1) % num_people] += amount;
            candies -= amount;
        }
        return res;
    }
};
