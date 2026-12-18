/*
 * Approach: normalise the paragraph (lowercase, punctuation -> space), split
 * into words, count the ones not in a banned hash set, and take the max.
 * Time: O(n + b), Space: O(n + b), n = paragraph length, b = banned size.
 */
class Solution {
public:
    string mostCommonWord(string paragraph, vector<string>& banned) {
        unordered_set<string> ban(banned.begin(), banned.end());
        for (char& c : paragraph)
            c = isalpha(static_cast<unsigned char>(c)) ? tolower(c) : ' ';

        unordered_map<string, int> freq;
        istringstream in(paragraph);
        string word, best;
        int bestCount = 0;
        while (in >> word) {
            if (ban.count(word)) continue;
            int f = ++freq[word];
            if (f > bestCount) {
                bestCount = f;
                best = word;
            }
        }
        return best;
    }
};
