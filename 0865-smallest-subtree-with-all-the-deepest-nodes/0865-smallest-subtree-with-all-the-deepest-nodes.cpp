/*
 * Approach: Post-order DFS returning (height, answer) for each subtree. If the
 * left and right heights are equal, this node is the LCA of the deepest nodes
 * below it; otherwise the answer comes from the taller side.
 * Time: O(n)  Space: O(h) recursion
 */
class Solution {
    pair<int, TreeNode*> dfs(TreeNode* node) {
        if (!node) return {0, nullptr};
        auto [lh, la] = dfs(node->left);
        auto [rh, ra] = dfs(node->right);
        if (lh == rh) return {lh + 1, node};
        return lh > rh ? make_pair(lh + 1, la) : make_pair(rh + 1, ra);
    }
public:
    TreeNode* subtreeWithAllDeepest(TreeNode* root) {
        return dfs(root).second;
    }
};
