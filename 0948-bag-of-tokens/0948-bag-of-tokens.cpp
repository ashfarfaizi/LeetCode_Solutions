/*
 * Approach: greedy with two pointers on the sorted tokens. Buy points with the
 * cheapest token while power allows; otherwise, if there is still a token left
 * to buy afterwards, sell one point for the most expensive token. Track the
 * best score seen along the way.
 *
 * Time:  O(n log n)
 * Space: O(1) extra (sorting in place)
 */
class Solution {
public:
    int bagOfTokensScore(vector<int>& tokens, int power) {
        sort(tokens.begin(), tokens.end());
        int lo = 0, hi = (int)tokens.size() - 1;
        int score = 0, best = 0;
        while (lo <= hi) {
            if (power >= tokens[lo]) {
                power -= tokens[lo++];
                best = max(best, ++score);
            } else if (score > 0 && lo < hi) {
                power += tokens[hi--];
                --score;
            } else {
                break;
            }
        }
        return best;
    }
};
