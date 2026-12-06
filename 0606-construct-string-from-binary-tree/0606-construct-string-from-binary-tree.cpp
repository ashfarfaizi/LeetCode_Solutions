/*
 * Approach: Preorder DFS. Emit the node value, then the left subtree in
 * parentheses. The right subtree is wrapped in parentheses only if it exists,
 * but an empty "()" is still needed for a missing left child when a right
 * child is present, so the tree stays unambiguous.
 *
 * Time:  O(n)  - every node is visited once (appends are amortized O(1)).
 * Space: O(h)  - recursion depth, plus the output string.
 */
class Solution {
public:
    string tree2str(TreeNode* root) {
        string out;
        build(root, out);
        return out;
    }

private:
    void build(TreeNode* node, string& out) {
        if (!node) return;
        out += to_string(node->val);
        if (!node->left && !node->right) return;

        out += '(';
        build(node->left, out);
        out += ')';

        if (node->right) {
            out += '(';
            build(node->right, out);
            out += ')';
        }
    }
};
