/*
 * Approach: Greedy with a min-heap. Tentatively use a ladder for every climb;
 * once climbs exceed the ladder count, pay for the smallest climb seen so far
 * with bricks. Stop when bricks run out.
 * Time: O(n log L)  Space: O(L)
 */
class Solution {
public:
    int furthestBuilding(vector<int>& heights, int bricks, int ladders) {
        priority_queue<int, vector<int>, greater<int>> climbs;
        for (int i = 0; i + 1 < (int)heights.size(); ++i) {
            int d = heights[i + 1] - heights[i];
            if (d <= 0) continue;
            climbs.push(d);
            if ((int)climbs.size() > ladders) {
                bricks -= climbs.top();
                climbs.pop();
                if (bricks < 0) return i;
            }
        }
        return (int)heights.size() - 1;
    }
};
