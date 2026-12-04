/*
 * Approach: Any sequence of smashes assigns each stone a + or - sign, so the
 * answer is the minimum |S1 - S2| over partitions into two groups. Use a
 * subset-sum bitset to find the largest reachable sum s <= total / 2;
 * the answer is total - 2s.
 * Time: O(n * total)  Space: O(total)
 */
class Solution {
public:
    int lastStoneWeightII(vector<int>& stones) {
        int total = accumulate(stones.begin(), stones.end(), 0);
        bitset<3001> reach;
        reach[0] = 1;
        for (int s : stones) reach |= reach << s;
        for (int s = total / 2; s >= 0; --s)
            if (reach[s]) return total - 2 * s;
        return total;
    }
};
