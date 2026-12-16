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
/*
 * Approach: An in-order traversal lists the nodes in sorted order. Rebuild
 * the tree by making the middle node the root and recursing on each half,
 * which keeps subtree sizes within one of each other. Existing nodes are
 * relinked rather than reallocated.
 *
 * Time:  O(n)
 * Space: O(n) for the node list
 */
class Solution {
public:
    TreeNode* balanceBST(TreeNode* root) {
        vector<TreeNode*> nodes;
        inorder(root, nodes);
        return build(nodes, 0, (int)nodes.size() - 1);
    }

private:
    void inorder(TreeNode* node, vector<TreeNode*>& out) {
        if (!node) return;
        inorder(node->left, out);
        out.push_back(node);
        inorder(node->right, out);
    }

    TreeNode* build(vector<TreeNode*>& nodes, int lo, int hi) {
        if (lo > hi) return nullptr;
        int mid = lo + (hi - lo) / 2;
        TreeNode* node = nodes[mid];
        node->left = build(nodes, lo, mid - 1);
        node->right = build(nodes, mid + 1, hi);
        return node;
    }
};
