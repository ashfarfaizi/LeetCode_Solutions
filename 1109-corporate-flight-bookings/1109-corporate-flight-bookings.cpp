/*
 * Approach: Difference array. For a booking [first, last, seats] add seats at
 * first - 1 and subtract it right after last; a running prefix sum then gives
 * the total for every flight.
 *
 * Time:  O(n + bookings)
 * Space: O(n) for the answer
 */
class Solution {
public:
    vector<int> corpFlightBookings(vector<vector<int>>& bookings, int n) {
        vector<int> diff(n + 1, 0);
        for (const auto& b : bookings) {
            diff[b[0] - 1] += b[2];
            diff[b[1]] -= b[2];
        }
        vector<int> res(n);
        int running = 0;
        for (int i = 0; i < n; ++i) {
            running += diff[i];
            res[i] = running;
        }
        return res;
    }
};
