/*
 * Approach: Set one bit per letter seen and check that all 26 bits end up set.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool checkIfPangram(string sentence) {
        int mask = 0;
        for (char c : sentence) mask |= 1 << (c - 'a');
        return mask == (1 << 26) - 1;
    }
};
