/*
 * Approach: Post-order DFS returning (sum, count) for each subtree. At each
 * node combine the children's results, and count the node when its value
 * equals sum / count using integer (floor) division.
 *
 * Time:  O(n)
 * Space: O(h) recursion depth.
 */
class Solution {
public:
    int averageOfSubtree(TreeNode* root) {
        int matches = 0;
        dfs(root, matches);
        return matches;
    }

private:
    pair<int, int> dfs(TreeNode* node, int& matches) {
        if (!node) return {0, 0};
        auto [ls, lc] = dfs(node->left, matches);
        auto [rs, rc] = dfs(node->right, matches);
        int sum = ls + rs + node->val, cnt = lc + rc + 1;
        if (sum / cnt == node->val) ++matches;
        return {sum, cnt};
    }
};
