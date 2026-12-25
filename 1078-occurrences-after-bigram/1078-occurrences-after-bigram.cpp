/*
 * Approach: Tokenize the text with a stringstream and slide a window of the
 * last two words; whenever they equal (first, second) the current word is
 * part of the answer.
 * Time: O(n)  Space: O(n) for the words collected
 */
class Solution {
public:
    vector<string> findOcurrences(string text, string first, string second) {
        istringstream in(text);
        vector<string> ans;
        string prev2, prev1, w;
        while (in >> w) {
            if (prev2 == first && prev1 == second) ans.push_back(w);
            prev2 = move(prev1);
            prev1 = w;
        }
        return ans;
    }
};
