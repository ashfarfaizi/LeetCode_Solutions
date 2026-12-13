/*
 * Approach: In a normally labelled tree the parent of x is x / 2. Each level
 * here is the mirror image of the normal labelling, and mirroring a label
 * inside level [lo, hi] maps x to lo + hi - x. So the zigzag parent of label
 * is (lo + hi - label) / 2. Walk up from the node and reverse the path.
 *
 * Time:  O(log label)
 * Space: O(log label) for the path
 */
class Solution {
public:
    vector<int> pathInZigZagTree(int label) {
        int level = 0;
        while ((1 << (level + 1)) <= label) ++level;
        vector<int> path;
        while (label >= 1) {
            path.push_back(label);
            int lo = 1 << level, hi = (1 << (level + 1)) - 1;
            label = (lo + hi - label) / 2;
            --level;
        }
        reverse(path.begin(), path.end());
        return path;
    }
};
