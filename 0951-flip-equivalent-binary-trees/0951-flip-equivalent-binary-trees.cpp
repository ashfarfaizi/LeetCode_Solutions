/*
 * Approach: Recursion. Two subtrees are flip equivalent if both are empty, or
 * their roots match and their children match either directly or crossed.
 * Values are unique, so at most one of the two pairings can succeed at each
 * node, keeping the work linear.
 * Time: O(min(n1, n2))  Space: O(h) recursion
 */
class Solution {
public:
    bool flipEquiv(TreeNode* a, TreeNode* b) {
        if (!a || !b) return a == b;
        if (a->val != b->val) return false;
        return (flipEquiv(a->left, b->left) && flipEquiv(a->right, b->right)) ||
               (flipEquiv(a->left, b->right) && flipEquiv(a->right, b->left));
    }
};
