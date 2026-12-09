/*
 * Approach: greedy with a max-heap of (remaining count, letter). Always try
 * to append the letter with the most copies left; if that would make three
 * in a row, append the next most frequent letter instead (once), then push
 * both back. Stop when no letter can be placed.
 *
 * Time:  O(a + b + c) - the heap never holds more than three entries
 * Space: O(1) besides the output
 */
class Solution {
public:
    string longestDiverseString(int a, int b, int c) {
        priority_queue<pair<int, char>> pq;
        if (a) pq.push({a, 'a'});
        if (b) pq.push({b, 'b'});
        if (c) pq.push({c, 'c'});
        string s;
        while (!pq.empty()) {
            auto [cnt, ch] = pq.top();
            pq.pop();
            int n = s.size();
            if (n >= 2 && s[n - 1] == ch && s[n - 2] == ch) {
                if (pq.empty()) break;
                auto [cnt2, ch2] = pq.top();
                pq.pop();
                s += ch2;
                if (--cnt2) pq.push({cnt2, ch2});
                pq.push({cnt, ch});
            } else {
                s += ch;
                if (--cnt) pq.push({cnt, ch});
            }
        }
        return s;
    }
};
