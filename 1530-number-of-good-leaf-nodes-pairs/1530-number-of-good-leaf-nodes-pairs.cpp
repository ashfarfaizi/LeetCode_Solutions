/**
 * Definition for a binary tree node.
 * struct TreeNode {
 *     int val;
 *     TreeNode *left;
 *     TreeNode *right;
 * };
 */
/*
 * Approach: Post-order DFS returning cnt[d] = number of leaves at depth d
 * below the node (only d <= distance matters). At each node, pair leaves
 * from the left and right subtrees whose depths sum to at most distance,
 * then shift the merged counts one level up.
 * Time: O(n * distance^2)  Space: O(h * distance)
 */
class Solution {
    int D, ans = 0;
    vector<int> dfs(TreeNode* node) {
        vector<int> cnt(D + 1, 0);
        if (!node) return cnt;
        if (!node->left && !node->right) { cnt[1] = 1; return cnt; }
        vector<int> L = dfs(node->left), R = dfs(node->right);
        for (int i = 1; i <= D; ++i)
            for (int j = 1; i + j <= D; ++j)
                ans += L[i] * R[j];
        for (int d = 1; d < D; ++d) cnt[d + 1] = L[d] + R[d];
        return cnt;
    }
public:
    int countPairs(TreeNode* root, int distance) {
        D = distance;
        ans = 0;
        dfs(root);
        return ans;
    }
};
