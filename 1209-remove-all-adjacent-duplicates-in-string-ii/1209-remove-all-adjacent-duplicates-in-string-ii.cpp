/*
 * Approach: Stack of (char, count). Push characters, bumping the count when
 * the top matches; pop the entry once its count reaches k. Rebuild the result
 * from the stack at the end.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    string removeDuplicates(string s, int k) {
        vector<pair<char, int>> st;
        for (char c : s) {
            if (!st.empty() && st.back().first == c) {
                if (++st.back().second == k) st.pop_back();
            } else {
                st.push_back({c, 1});
            }
        }
        string res;
        for (auto& [c, cnt] : st) res.append(cnt, c);
        return res;
    }
};
