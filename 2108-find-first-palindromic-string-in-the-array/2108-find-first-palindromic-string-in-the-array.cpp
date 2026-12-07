/*
 * Approach: Check each word in order with two pointers moving inward from
 * both ends; return the first word whose characters all match.
 *
 * Time:  O(total characters)
 * Space: O(1)
 */
class Solution {
public:
    string firstPalindrome(vector<string>& words) {
        for (const string& w : words)
            if (isPalindrome(w)) return w;
        return "";
    }

private:
    static bool isPalindrome(const string& w) {
        int i = 0, j = int(w.size()) - 1;
        while (i < j)
            if (w[i++] != w[j--]) return false;
        return true;
    }
};
