/*
 * Approach: Compute the tree height h (edges on the longest root-to-leaf
 * path). The grid has h+1 rows and 2^(h+1)-1 columns. Place the root in the
 * middle column of row 0, then recursively place each child at
 * col -/+ 2^(h-row-1) in the next row.
 * Time: O(h * 2^h) to build the grid, Space: O(h * 2^h)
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
public:
    vector<vector<string>> printTree(TreeNode* root) {
        int h = height(root);
        int cols = (1 << (h + 1)) - 1;
        vector<vector<string>> grid(h + 1, vector<string>(cols, ""));
        place(root, 0, (cols - 1) / 2, h, grid);
        return grid;
    }

private:
    int height(TreeNode* node) {
        if (!node) return -1;
        return 1 + max(height(node->left), height(node->right));
    }

    void place(TreeNode* node, int row, int col, int h, vector<vector<string>>& grid) {
        if (!node) return;
        grid[row][col] = to_string(node->val);
        if (row == h) return;
        int offset = 1 << (h - row - 1);
        place(node->left, row + 1, col - offset, h, grid);
        place(node->right, row + 1, col + offset, h, grid);
    }
};
