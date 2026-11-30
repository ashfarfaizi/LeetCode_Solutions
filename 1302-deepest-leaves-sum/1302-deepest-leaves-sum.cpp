/*
 * Approach: Level-order BFS; keep the sum of the current level and overwrite
 * it each level, so the last level's sum remains.
 * Time: O(n)  Space: O(w) where w is the max width
 */
class Solution {
public:
    int deepestLeavesSum(TreeNode* root) {
        if (!root) return 0;
        queue<TreeNode*> q;
        q.push(root);
        int sum = 0;
        while (!q.empty()) {
            sum = 0;
            for (int sz = (int)q.size(); sz > 0; --sz) {
                TreeNode* n = q.front(); q.pop();
                sum += n->val;
                if (n->left) q.push(n->left);
                if (n->right) q.push(n->right);
            }
        }
        return sum;
    }
};
