/*
 * Approach: Greedy jump game. For every start point record the farthest
 * end reachable by a clip starting there. Sweep t from 0 to time keeping
 * the farthest reach seen so far; whenever t hits the end of the current
 * coverage, take one more clip and extend coverage to that farthest reach.
 * If the farthest reach cannot move past t, there is a gap.
 *
 * Time:  O(n + time) - one pass over clips, one sweep over time.
 * Space: O(time) - farthest end per start point.
 */
class Solution {
public:
    int videoStitching(vector<vector<int>>& clips, int time) {
        vector<int> reach(time, 0);
        for (const auto& c : clips)
            if (c[0] < time) reach[c[0]] = max(reach[c[0]], c[1]);

        int count = 0, curEnd = 0, farthest = 0;
        for (int t = 0; t < time; ++t) {
            farthest = max(farthest, reach[t]);
            if (t == curEnd) {
                if (farthest <= t) return -1;
                ++count;
                curEnd = farthest;
            }
        }
        return count;
    }
};
