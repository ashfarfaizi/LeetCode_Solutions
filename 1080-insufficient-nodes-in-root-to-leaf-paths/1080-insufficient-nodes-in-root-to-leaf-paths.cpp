/*
 * Approach: Post-order DFS passing down the remaining budget (limit minus
 * the sum of ancestors). A leaf survives if its value meets the budget.
 * An internal node first prunes its children; it survives only if at
 * least one child survived, since every path through it goes via a child.
 *
 * Time:  O(n) - each node is visited once.
 * Space: O(h) - recursion depth.
 */
class Solution {
public:
    TreeNode* sufficientSubset(TreeNode* root, int limit) {
        if (!root) return nullptr;
        if (!root->left && !root->right)
            return root->val < limit ? nullptr : root;

        int rest = limit - root->val;
        root->left = sufficientSubset(root->left, rest);
        root->right = sufficientSubset(root->right, rest);
        return (root->left || root->right) ? root : nullptr;
    }
};
