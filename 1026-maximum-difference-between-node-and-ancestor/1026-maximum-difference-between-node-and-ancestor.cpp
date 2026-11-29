/*
 * Approach: DFS carrying the min and max values on the path from the root.
 * At each leaf (null child) the best difference for that path is max - min.
 * Time: O(n)   Space: O(h) recursion
 */
/**
 * Definition for a binary tree node.
 * struct TreeNode {
 *     int val;
 *     TreeNode *left;
 *     TreeNode *right;
 *     TreeNode() : val(0), left(nullptr), right(nullptr) {}
 *     TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
 *     TreeNode(int x, TreeNode *left, TreeNode *right) : val(x), left(left), right(right) {}
 * };
 */
class Solution {
    int dfs(TreeNode* node, int lo, int hi) {
        if (!node) return hi - lo;
        lo = min(lo, node->val);
        hi = max(hi, node->val);
        return max(dfs(node->left, lo, hi), dfs(node->right, lo, hi));
    }
public:
    int maxAncestorDiff(TreeNode* root) {
        return dfs(root, root->val, root->val);
    }
};
