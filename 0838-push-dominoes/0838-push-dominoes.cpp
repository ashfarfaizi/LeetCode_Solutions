/*
 * Approach: Two sweeps computing a signed force. Left-to-right, an 'R' sets
 * force n and it decays by 1 per cell until an 'L' resets it; right-to-left
 * does the same for 'L' with negative force. The sign of the sum at each
 * cell decides 'R', 'L' or '.'.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    string pushDominoes(string dominoes) {
        int n = dominoes.size();
        vector<int> force(n, 0);
        int f = 0;
        for (int i = 0; i < n; ++i) {
            if (dominoes[i] == 'R') f = n;
            else if (dominoes[i] == 'L') f = 0;
            else f = max(f - 1, 0);
            force[i] += f;
        }
        f = 0;
        for (int i = n - 1; i >= 0; --i) {
            if (dominoes[i] == 'L') f = n;
            else if (dominoes[i] == 'R') f = 0;
            else f = max(f - 1, 0);
            force[i] -= f;
        }
        string res(n, '.');
        for (int i = 0; i < n; ++i)
            res[i] = force[i] > 0 ? 'R' : force[i] < 0 ? 'L' : '.';
        return res;
    }
};
