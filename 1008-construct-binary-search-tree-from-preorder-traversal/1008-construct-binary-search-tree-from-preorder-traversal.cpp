/*
 * Approach: Recursive build with an upper bound. Consume values from the
 * preorder sequence while they fit below the current bound; the left subtree
 * is bounded by the node's value, the right subtree by the parent's bound.
 * Time: O(n)  Space: O(h) recursion
 */
class Solution {
    int idx = 0;
    TreeNode* build(const vector<int>& pre, int bound) {
        if (idx == (int)pre.size() || pre[idx] > bound) return nullptr;
        TreeNode* node = new TreeNode(pre[idx++]);
        node->left = build(pre, node->val);
        node->right = build(pre, bound);
        return node;
    }
public:
    TreeNode* bstFromPreorder(vector<int>& preorder) {
        idx = 0;
        return build(preorder, INT_MAX);
    }
};
