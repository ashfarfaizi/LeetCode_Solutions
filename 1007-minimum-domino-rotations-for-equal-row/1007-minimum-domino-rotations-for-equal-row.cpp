/*
 * Approach: any valid target value must appear on the first domino, so only
 * tops[0] and bottoms[0] are candidates. For each candidate, walk the row
 * counting how many tops / bottoms are missing it; bail out if some domino
 * has it on neither side.
 * Time: O(n)   Space: O(1)
 */
class Solution {
    int check(int x, const vector<int>& tops, const vector<int>& bottoms) {
        int rotTop = 0, rotBottom = 0;
        for (size_t i = 0; i < tops.size(); i++) {
            if (tops[i] != x && bottoms[i] != x) return -1;
            if (tops[i] != x) rotTop++;
            if (bottoms[i] != x) rotBottom++;
        }
        return min(rotTop, rotBottom);
    }
public:
    int minDominoRotations(vector<int>& tops, vector<int>& bottoms) {
        int a = check(tops[0], tops, bottoms);
        if (a != -1 || tops[0] == bottoms[0]) return a;
        return check(bottoms[0], tops, bottoms);
    }
};
