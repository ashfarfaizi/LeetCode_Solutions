/*
 * Approach: Post-order recursion. Prune the children first; if the node then
 * has no children and holds the target value, it becomes a leaf to delete,
 * so return nullptr to the parent (which may cascade upward).
 * Time: O(n)  Space: O(h) recursion stack
 */
class Solution {
public:
    TreeNode* removeLeafNodes(TreeNode* root, int target) {
        if (!root) return nullptr;
        root->left = removeLeafNodes(root->left, target);
        root->right = removeLeafNodes(root->right, target);
        if (!root->left && !root->right && root->val == target) return nullptr;
        return root;
    }
};
