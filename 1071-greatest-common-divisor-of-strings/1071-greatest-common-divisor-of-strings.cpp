/*
 * Approach: A common divisor exists iff str1 + str2 == str2 + str1. When it
 * does, the longest one is the prefix of length gcd(|str1|, |str2|).
 * Time: O(m + n)  Space: O(m + n)
 */
class Solution {
public:
    string gcdOfStrings(string str1, string str2) {
        if (str1 + str2 != str2 + str1) return "";
        return str1.substr(0, gcd(str1.size(), str2.size()));
    }
};
