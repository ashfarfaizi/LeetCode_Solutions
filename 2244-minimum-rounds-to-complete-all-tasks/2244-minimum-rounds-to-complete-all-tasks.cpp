/*
 * Approach: Count tasks per difficulty. A count of 1 can never be finished
 * (rounds take 2 or 3 tasks). Any other count c needs ceil(c / 3) rounds:
 * use as many triples as possible and turn a leftover 1 or 2 into pairs by
 * borrowing from a triple.
 *
 * Time:  O(n)
 * Space: O(n) for the counts
 */
class Solution {
public:
    int minimumRounds(vector<int>& tasks) {
        unordered_map<int, int> freq;
        for (int t : tasks) ++freq[t];
        int rounds = 0;
        for (auto& [level, c] : freq) {
            if (c == 1) return -1;
            rounds += (c + 2) / 3;
        }
        return rounds;
    }
};
