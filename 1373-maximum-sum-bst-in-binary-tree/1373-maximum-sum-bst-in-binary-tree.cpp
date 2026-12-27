/*
 * Approach: Post-order DFS returning, for each subtree, whether it is a BST
 * along with its min value, max value and sum. A node forms a BST when both
 * children do and left.max < node.val < right.min. Empty subtrees report
 * min = +inf and max = -inf so the checks hold trivially. Track the best
 * BST sum seen (starting at 0 for the empty tree).
 * Time: O(n)  Space: O(h) recursion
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
    struct Info {
        bool bst;
        int lo, hi, sum;
    };
    int best = 0;

    Info dfs(TreeNode* node) {
        if (!node) return {true, INT_MAX, INT_MIN, 0};
        Info l = dfs(node->left);
        Info r = dfs(node->right);
        if (l.bst && r.bst && l.hi < node->val && node->val < r.lo) {
            int sum = l.sum + r.sum + node->val;
            best = max(best, sum);
            return {true, min(l.lo, node->val), max(r.hi, node->val), sum};
        }
        return {false, 0, 0, 0};
    }

public:
    int maxSumBST(TreeNode* root) {
        best = 0;
        dfs(root);
        return best;
    }
};
