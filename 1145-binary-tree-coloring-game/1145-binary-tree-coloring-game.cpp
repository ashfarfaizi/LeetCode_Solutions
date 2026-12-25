/*
 * Approach: Subtree sizes. Player 1's node x splits the tree into at most three
 * regions: its left subtree, its right subtree, and everything above it. Player
 * 2 should start next to x in the largest region and claims all of it, so they
 * win iff that region has more than n / 2 nodes.
 * Time: O(n)  Space: O(h) recursion
 */
class Solution {
    int leftSize = 0, rightSize = 0;

    int count(TreeNode* node, int x) {
        if (!node) return 0;
        int l = count(node->left, x), r = count(node->right, x);
        if (node->val == x) { leftSize = l; rightSize = r; }
        return l + r + 1;
    }

public:
    bool btreeGameWinningMove(TreeNode* root, int n, int x) {
        count(root, x);
        int parentSide = n - leftSize - rightSize - 1;
        int best = max({leftSize, rightSize, parentSide});
        return best > n / 2;
    }
};
