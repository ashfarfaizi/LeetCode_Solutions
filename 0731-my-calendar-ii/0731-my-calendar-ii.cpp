/*
 * Approach: Keep two lists of half-open intervals: every booking, and every
 * region that is already double-booked (pairwise overlaps). A new booking is
 * rejected if it hits any double-booked region; otherwise its overlaps with
 * existing bookings become new double-booked regions, and it is stored.
 *
 * Time:  O(n) per book call, O(n^2) over n calls
 * Space: O(n)
 */
class MyCalendarTwo {
    vector<pair<int, int>> booked, overlaps;

public:
    MyCalendarTwo() {}

    bool book(int start, int end) {
        for (auto& [s, e] : overlaps)
            if (start < e && s < end) return false;
        for (auto& [s, e] : booked)
            if (start < e && s < end)
                overlaps.emplace_back(max(start, s), min(end, e));
        booked.emplace_back(start, end);
        return true;
    }
};
