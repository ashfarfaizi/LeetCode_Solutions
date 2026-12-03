/*
 * Approach: BFS by length. Start from the digits 1..9 and extend each number
 * by last digit + k and last digit - k when in range (only once if k == 0),
 * repeating n - 1 times.
 * Time: O(2^n)  Space: O(2^n)
 */
class Solution {
public:
    vector<int> numsSameConsecDiff(int n, int k) {
        vector<int> cur;
        for (int d = 1; d <= 9; ++d) cur.push_back(d);
        for (int len = 1; len < n; ++len) {
            vector<int> next;
            for (int x : cur) {
                int last = x % 10;
                if (last + k <= 9) next.push_back(x * 10 + last + k);
                if (k > 0 && last - k >= 0) next.push_back(x * 10 + last - k);
            }
            cur.swap(next);
        }
        return cur;
    }
};
