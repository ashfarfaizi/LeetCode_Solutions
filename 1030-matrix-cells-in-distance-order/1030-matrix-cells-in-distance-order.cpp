/*
 * Approach: Counting sort by distance. The Manhattan distance is bounded by
 * rows + cols - 2, so bucket every cell by its distance and then emit the
 * buckets from nearest to farthest.
 *
 * Time:  O(rows * cols) - each cell is bucketed and emitted once.
 * Space: O(rows * cols) - the buckets.
 */
class Solution {
public:
    vector<vector<int>> allCellsDistOrder(int rows, int cols, int rCenter, int cCenter) {
        vector<vector<vector<int>>> buckets(rows + cols);
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                buckets[abs(r - rCenter) + abs(c - cCenter)].push_back({r, c});

        vector<vector<int>> ans;
        ans.reserve(rows * cols);
        for (auto& b : buckets)
            for (auto& cell : b) ans.push_back(move(cell));
        return ans;
    }
};
