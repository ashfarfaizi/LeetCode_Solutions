/*
 * Approach: Single pass building a new string, writing "[.]" in place of
 * every '.' and copying every other character as is.
 *
 * Time:  O(n)
 * Space: O(n) for the output.
 */
class Solution {
public:
    string defangIPaddr(string address) {
        string res;
        res.reserve(address.size() + 6);
        for (char c : address) {
            if (c == '.') res += "[.]";
            else res += c;
        }
        return res;
    }
};
