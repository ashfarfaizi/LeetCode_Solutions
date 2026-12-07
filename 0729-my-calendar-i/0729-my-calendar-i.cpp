/*
 * Approach: Keep booked intervals in an ordered map keyed by start time.
 * For a new [start, end), the only candidates for overlap are the first
 * booking starting at or after `start` (it must begin at or after `end`) and
 * the booking just before it (it must end at or before `start`).
 *
 * Time:  O(log n) per booking
 * Space: O(n)
 */
class MyCalendar {
public:
    MyCalendar() {}

    bool book(int startTime, int endTime) {
        auto next = bookings.lower_bound(startTime);
        if (next != bookings.end() && next->first < endTime) return false;
        if (next != bookings.begin() && prev(next)->second > startTime) return false;
        bookings[startTime] = endTime;
        return true;
    }

private:
    map<int, int> bookings;  // start -> end
};
