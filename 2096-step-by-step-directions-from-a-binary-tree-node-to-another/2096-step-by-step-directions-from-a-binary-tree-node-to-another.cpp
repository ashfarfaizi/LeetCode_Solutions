/*
 * Approach: Find the root-to-node path (as 'L'/'R' moves) for both the start
 * and destination values. Strip their common prefix, which corresponds to
 * the path down to the lowest common ancestor. Every remaining step of the
 * start path becomes a 'U', followed by the remaining destination path.
 *
 * Time:  O(n)  - each path search visits every node at most once.
 * Space: O(h)  - recursion depth plus path strings (h = tree height).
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
    bool findPath(TreeNode* node, int target, string& path) {
        if (!node) return false;
        if (node->val == target) return true;
        path.push_back('L');
        if (findPath(node->left, target, path)) return true;
        path.back() = 'R';
        if (findPath(node->right, target, path)) return true;
        path.pop_back();
        return false;
    }

public:
    string getDirections(TreeNode* root, int startValue, int destValue) {
        string toStart, toDest;
        findPath(root, startValue, toStart);
        findPath(root, destValue, toDest);
        size_t k = 0;
        while (k < toStart.size() && k < toDest.size() && toStart[k] == toDest[k]) ++k;
        return string(toStart.size() - k, 'U') + toDest.substr(k);
    }
};
