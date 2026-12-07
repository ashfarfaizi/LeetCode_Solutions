/*
 * Approach: Process meetings by start time with two min-heaps: free rooms
 * by index, and busy rooms by (end time, index). Before each meeting,
 * release every room that has finished by its start. If a room is free,
 * take the lowest index; otherwise wait for the earliest-ending room and
 * delay the meeting, keeping its duration. Count uses per room.
 *
 * Time:  O(m log m + m log n) for m meetings and n rooms.
 * Space: O(n)
 */
class Solution {
public:
    int mostBooked(int n, vector<vector<int>>& meetings) {
        sort(meetings.begin(), meetings.end());
        priority_queue<int, vector<int>, greater<int>> freeRooms;
        for (int i = 0; i < n; ++i) freeRooms.push(i);

        using Busy = pair<long long, int>;  // end time, room
        priority_queue<Busy, vector<Busy>, greater<Busy>> busy;
        vector<int> uses(n, 0);

        for (const auto& m : meetings) {
            long long start = m[0], duration = m[1] - m[0];
            while (!busy.empty() && busy.top().first <= start) {
                freeRooms.push(busy.top().second);
                busy.pop();
            }
            if (!freeRooms.empty()) {
                int room = freeRooms.top();
                freeRooms.pop();
                busy.push({start + duration, room});
                ++uses[room];
            } else {
                auto [end, room] = busy.top();
                busy.pop();
                busy.push({end + duration, room});
                ++uses[room];
            }
        }
        return int(max_element(uses.begin(), uses.end()) - uses.begin());
    }
};
