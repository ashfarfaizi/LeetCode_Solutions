/*
 * Approach: Direct simulation. Store obstacles in a hash set keyed by a packed
 * 64-bit coordinate, rotate a direction index on -1 / -2, and step one unit
 * at a time for forward moves (each move is at most 9 units), stopping early
 * at an obstacle. Track the max of x^2 + y^2 after every step.
 * Time: O(C * 9 + O)  Space: O(O) for obstacles
 */
class Solution {
    static long long key(long long x, long long y) { return (x << 32) ^ (y & 0xffffffffLL); }
public:
    int robotSim(vector<int>& commands, vector<vector<int>>& obstacles) {
        unordered_set<long long> blocked;
        for (auto& o : obstacles) blocked.insert(key(o[0], o[1]));
        const int dx[] = {0, 1, 0, -1}, dy[] = {1, 0, -1, 0};  // N, E, S, W
        int dir = 0, x = 0, y = 0, best = 0;
        for (int c : commands) {
            if (c == -1) dir = (dir + 1) % 4;
            else if (c == -2) dir = (dir + 3) % 4;
            else {
                for (int s = 0; s < c; ++s) {
                    int nx = x + dx[dir], ny = y + dy[dir];
                    if (blocked.count(key(nx, ny))) break;
                    x = nx; y = ny;
                    best = max(best, x * x + y * y);
                }
            }
        }
        return best;
    }
};
