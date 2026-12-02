/*
 * Approach: DP over prefixes. Let ones = number of '1's seen so far and
 * flips = min flips to make the prefix monotone. On a '1' nothing breaks
 * (ones++). On a '0' we either flip it to '1' (flips + 1) or flip every
 * earlier '1' to '0' (ones); take the minimum.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int minFlipsMonoIncr(string s) {
        int ones = 0, flips = 0;
        for (char c : s) {
            if (c == '1') ++ones;
            else flips = min(flips + 1, ones);
        }
        return flips;
    }
};
