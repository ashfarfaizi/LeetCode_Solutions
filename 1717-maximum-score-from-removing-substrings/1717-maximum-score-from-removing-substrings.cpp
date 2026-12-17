/*
 * Approach: Greedy with a stack-like string. Remove the higher-scoring
 * pair first in one pass, then remove the other pair from what remains.
 * Taking the more valuable pair first never reduces the total.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    int maximumGain(string s, int x, int y) {
        string first = "ab", second = "ba";
        if (y > x) {
            swap(first, second);
            swap(x, y);
        }
        int score = 0;
        string rest = strip(s, first, x, score);
        strip(rest, second, y, score);
        return score;
    }

private:
    string strip(const string& s, const string& pat, int pts, int& score) {
        string st;
        for (char c : s) {
            if (!st.empty() && st.back() == pat[0] && c == pat[1]) {
                st.pop_back();
                score += pts;
            } else {
                st.push_back(c);
            }
        }
        return st;
    }
};
