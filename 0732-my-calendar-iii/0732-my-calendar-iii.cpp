/*
 * Approach: Sweep line over a sorted difference map. Each booking adds +1 at
 * its start and -1 at its end; walking the map in key order and keeping a
 * running sum gives the number of overlapping events at every point, whose
 * maximum is the answer.
 *
 * Time:  O(n) per book call (O(n^2) total for n calls)
 * Space: O(n)
 */
class MyCalendarThree {
    map<int, int> delta;

public:
    MyCalendarThree() {}

    int book(int startTime, int endTime) {
        ++delta[startTime];
        --delta[endTime];
        int active = 0, best = 0;
        for (auto& [t, d] : delta) {
            active += d;
            best = max(best, active);
        }
        return best;
    }
};
