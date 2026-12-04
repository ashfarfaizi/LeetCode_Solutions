/*
 * Approach: Post-order DFS returning (depth of subtree, LCA of its deepest
 * leaves). If both children are equally deep the current node is the LCA;
 * otherwise inherit the answer from the deeper child.
 * Time: O(n)  Space: O(h)
 */
class Solution {
    pair<int, TreeNode*> dfs(TreeNode* node) {
        if (!node) return {0, nullptr};
        auto [ld, la] = dfs(node->left);
        auto [rd, ra] = dfs(node->right);
        if (ld == rd) return {ld + 1, node};
        return ld > rd ? make_pair(ld + 1, la) : make_pair(rd + 1, ra);
    }
public:
    TreeNode* lcaDeepestLeaves(TreeNode* root) {
        return dfs(root).second;
    }
};
