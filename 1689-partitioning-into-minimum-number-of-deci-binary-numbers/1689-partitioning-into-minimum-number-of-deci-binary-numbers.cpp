/*
 * Approach: Each deci-binary number contributes at most 1 to any digit
 * position, so a digit d needs at least d of them; and the largest digit's
 * count is always enough. The answer is simply the maximum digit.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int minPartitions(string n) {
        char mx = '0';
        for (char c : n) mx = max(mx, c);
        return mx - '0';
    }
};
