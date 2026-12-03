/*
 * Approach: Greedy on the digit string. Scan right to left; whenever a digit
 * is larger than the one after it, decrement it and remember that every
 * digit after it should become 9. Finally fill from that mark with 9s.
 * Time: O(d)  Space: O(d), d = number of digits
 */
class Solution {
public:
    int monotoneIncreasingDigits(int n) {
        string s = to_string(n);
        int mark = s.size();
        for (int i = (int)s.size() - 1; i > 0; --i) {
            if (s[i - 1] > s[i]) {
                --s[i - 1];
                mark = i;
            }
        }
        for (int i = mark; i < (int)s.size(); ++i) s[i] = '9';
        return stoi(s);
    }
};
