/*
 * Approach: collect the vowels, sort them by ASCII value (uppercase sorts
 * before lowercase), then write them back into the vowel positions in order.
 * Consonants stay where they are.
 *
 * Time:  O(n log n)
 * Space: O(n)
 */
class Solution {
    static bool isVowel(char c) {
        return string("aeiouAEIOU").find(c) != string::npos;
    }

public:
    string sortVowels(string s) {
        string vowels;
        for (char c : s)
            if (isVowel(c)) vowels += c;
        sort(vowels.begin(), vowels.end());
        size_t j = 0;
        for (char& c : s)
            if (isVowel(c)) c = vowels[j++];
        return s;
    }
};
