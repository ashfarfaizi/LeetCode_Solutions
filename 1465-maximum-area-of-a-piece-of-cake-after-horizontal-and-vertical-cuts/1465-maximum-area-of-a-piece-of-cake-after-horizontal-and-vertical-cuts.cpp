/*
 * Approach: Greedy. Every piece is one horizontal strip crossed with one
 * vertical strip, so the largest piece is (largest gap between horizontal
 * cuts) * (largest gap between vertical cuts). Sort each cut list and scan
 * the gaps, including the cake's edges.
 *
 * Time:  O(h log h + v log v) for the sorts
 * Space: O(1) extra (sorting in place)
 */
class Solution {
public:
    int maxArea(int h, int w, vector<int>& horizontalCuts, vector<int>& verticalCuts) {
        const long long MOD = 1'000'000'007;
        long long maxH = maxGap(horizontalCuts, h);
        long long maxW = maxGap(verticalCuts, w);
        return (int)(maxH * maxW % MOD);
    }

private:
    static int maxGap(vector<int>& cuts, int length) {
        sort(cuts.begin(), cuts.end());
        int best = max(cuts.front(), length - cuts.back());
        for (size_t i = 1; i < cuts.size(); ++i) best = max(best, cuts[i] - cuts[i - 1]);
        return best;
    }
};
