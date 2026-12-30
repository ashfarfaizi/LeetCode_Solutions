/*
 * Approach: Split the sentence on spaces. For each word, keep it as-is if it
 * starts with a vowel, otherwise rotate its first letter to the end. Then
 * append "ma" and one more 'a' than the previous word got.
 * Time: O(n^2) in the worst case for the growing 'a' suffixes, Space: O(n^2)
 */
class Solution {
public:
    string toGoatLatin(string sentence) {
        auto isVowel = [](char c) {
            c = tolower(c);
            return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
        };
        istringstream in(sentence);
        string word, result, suffix = "a";
        while (in >> word) {
            if (!result.empty()) result += ' ';
            if (isVowel(word[0])) result += word;
            else result += word.substr(1) + word[0];
            result += "ma" + suffix;
            suffix += 'a';
        }
        return result;
    }
};
