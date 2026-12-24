/*
 * Approach: DFS carrying the value of the path so far. Moving to a child
 * shifts the value left by one and appends the child's bit; at a leaf the
 * accumulated value is added to the total.
 *
 * Time:  O(n) - each node is visited once.
 * Space: O(h) - recursion depth equals the tree height.
 */
class Solution {
public:
    int sumRootToLeaf(TreeNode* root) {
        return dfs(root, 0);
    }

private:
    int dfs(TreeNode* node, int acc) {
        if (!node) return 0;
        acc = (acc << 1) | node->val;
        if (!node->left && !node->right) return acc;
        return dfs(node->left, acc) + dfs(node->right, acc);
    }
};
