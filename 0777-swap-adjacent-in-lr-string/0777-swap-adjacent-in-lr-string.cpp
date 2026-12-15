/*
 * Approach: Two pointers. "XL"->"LX" lets an L move left through X's and
 * "RX"->"XR" lets an R move right; L and R can never pass each other. So,
 * skipping X's, both strings must list the same L/R sequence, every L must
 * end at an index <= its start, and every R at an index >= its start.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool canTransform(string start, string result) {
        int n = start.size(), i = 0, j = 0;
        while (true) {
            while (i < n && start[i] == 'X') ++i;
            while (j < n && result[j] == 'X') ++j;
            if (i == n || j == n) return i == n && j == n;
            if (start[i] != result[j]) return false;
            if (start[i] == 'L' && j > i) return false;
            if (start[i] == 'R' && j < i) return false;
            ++i;
            ++j;
        }
    }
};
