/*
 * Approach: Treat the string as an implicit stack: increase a counter on
 * '(' and decrease it on ')', remembering the highest value reached.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int maxDepth(string s) {
        int depth = 0, best = 0;
        for (char c : s) {
            if (c == '(') best = max(best, ++depth);
            else if (c == ')') --depth;
        }
        return best;
    }
};
