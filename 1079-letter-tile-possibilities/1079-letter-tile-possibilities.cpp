/*
 * Approach: Backtracking over letter counts rather than positions, which
 * removes duplicate sequences automatically. At each step try every letter
 * that still has a tile left: that forms one new sequence, then recurse to
 * extend it further, and restore the count afterwards.
 *
 * Time:  O(number of distinct sequences) - each is generated once
 *        (bounded by sum over k of n!/(n-k)!, with n <= 7).
 * Space: O(n) - recursion depth plus 26 counters.
 */
class Solution {
public:
    int numTilePossibilities(string tiles) {
        array<int, 26> cnt{};
        for (char c : tiles) ++cnt[c - 'A'];
        return dfs(cnt);
    }

private:
    int dfs(array<int, 26>& cnt) {
        int total = 0;
        for (int i = 0; i < 26; ++i) {
            if (cnt[i] == 0) continue;
            --cnt[i];
            total += 1 + dfs(cnt);
            ++cnt[i];
        }
        return total;
    }
};
