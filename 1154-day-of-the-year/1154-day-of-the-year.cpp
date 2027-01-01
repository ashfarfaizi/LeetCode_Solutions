/*
 * Approach: Parse year, month and day from the fixed "YYYY-MM-DD" layout, sum
 * the lengths of the months before the given one, and add one day for
 * February when the year is a Gregorian leap year and the month is after it.
 *
 * Time:  O(1)
 * Space: O(1)
 */
class Solution {
public:
    int dayOfYear(string date) {
        int y = stoi(date.substr(0, 4));
        int m = stoi(date.substr(5, 2));
        int d = stoi(date.substr(8, 2));
        static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int total = d;
        for (int i = 0; i < m - 1; ++i) total += days[i];
        bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        if (leap && m > 2) ++total;
        return total;
    }
};
