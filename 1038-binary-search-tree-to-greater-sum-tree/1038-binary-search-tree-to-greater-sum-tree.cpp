/*
 * Approach: reverse in-order traversal (right, node, left) visits values in
 * decreasing order; keep a running sum and assign it to each node.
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
    int running = 0;
    void visit(TreeNode* node) {
        if (!node) return;
        visit(node->right);
        running += node->val;
        node->val = running;
        visit(node->left);
    }
public:
    TreeNode* bstToGst(TreeNode* root) {
        running = 0;
        visit(root);
        return root;
    }
};
