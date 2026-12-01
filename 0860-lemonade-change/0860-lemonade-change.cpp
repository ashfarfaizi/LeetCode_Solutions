/*
 * Approach: Greedy. Track counts of $5 and $10 bills. For a $20, prefer giving
 * back $10 + $5 (keeps more $5 bills, which are more flexible), else 3 x $5.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    bool lemonadeChange(vector<int>& bills) {
        int five = 0, ten = 0;
        for (int b : bills) {
            if (b == 5) {
                ++five;
            } else if (b == 10) {
                if (five == 0) return false;
                --five; ++ten;
            } else {
                if (ten > 0 && five > 0) { --ten; --five; }
                else if (five >= 3) five -= 3;
                else return false;
            }
        }
        return true;
    }
};
