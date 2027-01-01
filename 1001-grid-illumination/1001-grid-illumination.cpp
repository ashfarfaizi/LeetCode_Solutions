/*
 * Approach: Hash counting. Each lamp lights its row, column, diagonal (r-c)
 * and anti-diagonal (r+c), so keep a count of active lamps per line plus a
 * set of lamp positions (deduplicated). A query cell is lit if any of its four
 * lines has a positive count. Afterwards switch off every lamp in the 3x3
 * neighbourhood, decrementing its four line counters.
 *
 * Time:  O(L + Q) expected, with L lamps and Q queries (9 lookups per query).
 * Space: O(L)
 */
class Solution {
public:
    vector<int> gridIllumination(int n, vector<vector<int>>& lamps, vector<vector<int>>& queries) {
        unordered_map<long long, int> row, col, diag, anti;
        unordered_set<long long> on;
        auto key = [n](long long r, long long c) { return r * n + c; };
        for (auto& l : lamps) {
            long long r = l[0], c = l[1];
            if (!on.insert(key(r, c)).second) continue;
            ++row[r]; ++col[c]; ++diag[r - c]; ++anti[r + c];
        }
        vector<int> ans;
        ans.reserve(queries.size());
        for (auto& q : queries) {
            long long r = q[0], c = q[1];
            bool lit = row[r] > 0 || col[c] > 0 || diag[r - c] > 0 || anti[r + c] > 0;
            ans.push_back(lit ? 1 : 0);
            for (long long dr = -1; dr <= 1; ++dr) {
                for (long long dc = -1; dc <= 1; ++dc) {
                    long long nr = r + dr, nc = c + dc;
                    if (nr < 0 || nc < 0 || nr >= n || nc >= n) continue;
                    if (on.erase(key(nr, nc))) {
                        --row[nr]; --col[nc]; --diag[nr - nc]; --anti[nr + nc];
                    }
                }
            }
        }
        return ans;
    }
};
