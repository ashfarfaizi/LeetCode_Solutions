/*
 * Approach: Greedy / geometry. If any ghost can reach the target at least as
 * fast as we can (Manhattan distance), it can simply wait there, so we lose.
 * Otherwise no ghost can intercept us anywhere along a shortest path, so we
 * escape.
 * Time: O(g) for g ghosts, Space: O(1)
 */
class Solution {
public:
    bool escapeGhosts(vector<vector<int>>& ghosts, vector<int>& target) {
        int ours = abs(target[0]) + abs(target[1]);
        for (const auto& g : ghosts) {
            int theirs = abs(g[0] - target[0]) + abs(g[1] - target[1]);
            if (theirs <= ours) return false;
        }
        return true;
    }
};
