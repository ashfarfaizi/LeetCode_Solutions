/*
 * Approach: Walk the string once; any character in 'A'..'Z' is shifted into
 * the lowercase range by adding ('a' - 'A'). Everything else is untouched.
 *
 * Time:  O(n)
 * Space: O(1) extra (modifies the copy in place)
 */
class Solution {
public:
    string toLowerCase(string s) {
        for (char& c : s)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        return s;
    }
};
