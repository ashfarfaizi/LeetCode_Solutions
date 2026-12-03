/*
 * Approach: Level-order traversal recording each target's parent. Within one
 * level, if both targets appear they are cousins iff their parents differ;
 * if only one appears at a level, they cannot be cousins.
 * Time: O(n)  Space: O(w), w = max width of the tree
 */
class Solution {
public:
    bool isCousins(TreeNode* root, int x, int y) {
        queue<pair<TreeNode*, TreeNode*>> q;  // node, parent
        q.push({root, nullptr});
        while (!q.empty()) {
            TreeNode *px = nullptr, *py = nullptr;
            bool fx = false, fy = false;
            for (int sz = q.size(); sz > 0; --sz) {
                auto [node, parent] = q.front();
                q.pop();
                if (node->val == x) { fx = true; px = parent; }
                if (node->val == y) { fy = true; py = parent; }
                if (node->left) q.push({node->left, node});
                if (node->right) q.push({node->right, node});
            }
            if (fx && fy) return px != py;
            if (fx || fy) return false;
        }
        return false;
    }
};
