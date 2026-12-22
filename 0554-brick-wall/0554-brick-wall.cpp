#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    int leastBricks(vector<vector<int>>& wall) {
        int totalRows = static_cast<int>(wall.size());
        vector<long long> internalEdges;

        size_t totalBricks = 0;
        for (const auto& row : wall) {
            totalBricks += row.size();
        }
        internalEdges.reserve(totalBricks);

        for (const auto& row : wall) {
            long long currentX = 0;
            for (size_t i = 0; i + 1 < row.size(); ++i) {
                currentX += row[i];
                internalEdges.push_back(currentX);
            }
        }

        if (internalEdges.empty()) {
            return totalRows;
        }

        sort(internalEdges.begin(), internalEdges.end());

        int maxAlignedGaps = 1;
        int currentStreak = 1;

        for (size_t i = 1; i < internalEdges.size(); ++i) {
            if (internalEdges[i] == internalEdges[i - 1]) {
                ++currentStreak;
                maxAlignedGaps = max(maxAlignedGaps, currentStreak);
            } else {
                currentStreak = 1;
            }
        }

        return totalRows - maxAlignedGaps;
    }
};
