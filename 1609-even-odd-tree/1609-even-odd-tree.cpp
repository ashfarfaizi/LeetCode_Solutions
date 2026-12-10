/*
 * Approach: level-order BFS. On even levels values must be odd and strictly
 * increasing left to right; on odd levels they must be even and strictly
 * decreasing. Track the previous value on each level and fail fast.
 *
 * Time:  O(n)
 * Space: O(w), where w is the maximum width of the tree
 */
class Solution {
public:
    bool isEvenOddTree(TreeNode* root) {
        queue<TreeNode*> q;
        q.push(root);
        for (int level = 0; !q.empty(); ++level) {
            bool even = level % 2 == 0;
            int prev = even ? INT_MIN : INT_MAX;
            for (int k = q.size(); k > 0; --k) {
                TreeNode* node = q.front();
                q.pop();
                int v = node->val;
                if (even && (v % 2 == 0 || v <= prev)) return false;
                if (!even && (v % 2 == 1 || v >= prev)) return false;
                prev = v;
                if (node->left) q.push(node->left);
                if (node->right) q.push(node->right);
            }
        }
        return true;
    }
};
