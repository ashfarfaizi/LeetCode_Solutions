/*
 * Approach: Walk the array decoding greedily: a 1 always starts a two-bit
 * character, a 0 is a one-bit character. The last character is one-bit
 * exactly when decoding lands on index n - 1.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    bool isOneBitCharacter(vector<int>& bits) {
        int n = bits.size(), i = 0;
        while (i < n - 1) i += bits[i] + 1;
        return i == n - 1;
    }
};
