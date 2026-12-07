/*
 * Approach: Preorder emits a node before its subtrees, postorder after.
 * Walk preorder with an index, creating nodes; recurse into children until
 * the current node's value is the next one in postorder, which means its
 * subtree is complete. The first child becomes left, the second right.
 *
 * Time:  O(n)
 * Space: O(h) recursion depth.
 */
class Solution {
public:
    TreeNode* constructFromPrePost(vector<int>& preorder, vector<int>& postorder) {
        int pre = 0, post = 0;
        return build(preorder, postorder, pre, post);
    }

private:
    TreeNode* build(const vector<int>& preorder, const vector<int>& postorder, int& pre, int& post) {
        TreeNode* node = new TreeNode(preorder[pre++]);
        if (node->val != postorder[post])
            node->left = build(preorder, postorder, pre, post);
        if (node->val != postorder[post])
            node->right = build(preorder, postorder, pre, post);
        ++post;
        return node;
    }
};
