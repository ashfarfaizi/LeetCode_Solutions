/*
 * Approach: Sweep the days in order. Sort events by start day; on each day
 * push the end days of every event that has started into a min-heap, drop
 * events that already ended, and attend the one ending soonest. Attending
 * the most urgent event never hurts the remaining choices.
 *
 * Time:  O(n log n + D log n), D = last end day
 * Space: O(n) for the heap
 */
class Solution {
public:
    int maxEvents(vector<vector<int>>& events) {
        sort(events.begin(), events.end());
        priority_queue<int, vector<int>, greater<int>> ends;
        int i = 0, n = events.size(), attended = 0;
        for (int day = 1; i < n || !ends.empty(); ++day) {
            if (ends.empty() && i < n && events[i][0] > day) day = events[i][0];
            while (i < n && events[i][0] == day) ends.push(events[i++][1]);
            while (!ends.empty() && ends.top() < day) ends.pop();
            if (!ends.empty()) {
                ends.pop();
                ++attended;
            }
        }
        return attended;
    }
};
