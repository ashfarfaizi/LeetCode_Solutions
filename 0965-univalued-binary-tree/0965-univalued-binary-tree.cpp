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
 * Approach: DFS comparing every node against the root's value, short-
 * circuiting as soon as a mismatch is found.
 * Time: O(n)  Space: O(h) recursion stack
 */
class Solution {
    bool same(TreeNode* node, int v) {
        return !node || (node->val == v && same(node->left, v) && same(node->right, v));
    }
public:
    bool isUnivalTree(TreeNode* root) {
        return same(root, root->val);
    }
};
