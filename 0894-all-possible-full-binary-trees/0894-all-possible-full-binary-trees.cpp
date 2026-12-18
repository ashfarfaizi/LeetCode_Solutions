/*
 * Approach: memoised recursion. A full tree has an odd node count; for n
 * nodes, give i nodes to the left (odd) and n-1-i to the right, and combine
 * every left shape with every right shape. Subtrees are shared between
 * results, which LeetCode allows.
 * Time: O(C(n/2) * n) roughly (Catalan growth), Space: same for the output.
 */
class Solution {
    unordered_map<int, vector<TreeNode*>> memo;
public:
    vector<TreeNode*> allPossibleFBT(int n) {
        if (n % 2 == 0) return {};
        if (n == 1) return {new TreeNode(0)};
        auto it = memo.find(n);
        if (it != memo.end()) return it->second;

        vector<TreeNode*> res;
        for (int left = 1; left < n; left += 2) {
            int right = n - 1 - left;
            for (TreeNode* l : allPossibleFBT(left))
                for (TreeNode* r : allPossibleFBT(right))
                    res.push_back(new TreeNode(0, l, r));
        }
        return memo[n] = res;
    }
};
