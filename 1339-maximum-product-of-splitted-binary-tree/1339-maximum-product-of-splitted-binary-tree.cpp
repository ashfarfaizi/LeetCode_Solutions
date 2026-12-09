/*
 * Approach: removing one edge splits the tree into a subtree with sum s and
 * the rest with sum total - s. One DFS computes the total; a second DFS
 * computes every subtree sum and tracks the best s * (total - s) in 64-bit
 * arithmetic. Only the final maximum is reduced modulo 1e9 + 7.
 *
 * Time:  O(n)
 * Space: O(h) recursion depth
 */
class Solution {
public:
    int maxProduct(TreeNode* root) {
        total_ = sum(root);
        best_ = 0;
        sum(root, true);
        return static_cast<int>(best_ % 1000000007LL);
    }

private:
    long long total_ = 0, best_ = 0;

    long long sum(TreeNode* node, bool track = false) {
        if (!node) return 0;
        long long s = node->val + sum(node->left, track) + sum(node->right, track);
        if (track) best_ = max(best_, s * (total_ - s));
        return s;
    }
};
