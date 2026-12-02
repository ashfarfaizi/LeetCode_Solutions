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
 * Approach: Level-order BFS that also enqueues null children. In a complete
 * tree, once the first null is dequeued every remaining entry must be null;
 * seeing a real node after a gap means the tree is not complete.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    bool isCompleteTree(TreeNode* root) {
        queue<TreeNode*> q;
        q.push(root);
        bool gap = false;
        while (!q.empty()) {
            TreeNode* node = q.front();
            q.pop();
            if (!node) {
                gap = true;
                continue;
            }
            if (gap) return false;
            q.push(node->left);
            q.push(node->right);
        }
        return true;
    }
};
