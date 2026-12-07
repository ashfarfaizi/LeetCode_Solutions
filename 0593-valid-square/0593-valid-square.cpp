/*
 * Approach: Compute the six pairwise squared distances. Four points form a
 * square exactly when there are only two distinct non-zero distances: the
 * smaller appears four times (sides) and the larger twice (diagonals).
 * Squared distances keep everything in integers.
 *
 * Time:  O(1)
 * Space: O(1)
 */
class Solution {
public:
    bool validSquare(vector<int>& p1, vector<int>& p2, vector<int>& p3, vector<int>& p4) {
        vector<vector<int>*> pts{&p1, &p2, &p3, &p4};
        map<long long, int> freq;
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j) {
                long long dx = (*pts[i])[0] - (*pts[j])[0];
                long long dy = (*pts[i])[1] - (*pts[j])[1];
                long long d = dx * dx + dy * dy;
                if (d == 0) return false;
                ++freq[d];
            }
        return freq.size() == 2 && freq.begin()->second == 4 && freq.rbegin()->second == 2;
    }
};
