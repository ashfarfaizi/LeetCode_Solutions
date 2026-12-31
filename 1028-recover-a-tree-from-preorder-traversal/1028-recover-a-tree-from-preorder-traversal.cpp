/*
 * Approach: Iterative parse with a stack holding the current root-to-node
 * path. For each token read the dash count (depth) and the value. Pop the
 * stack until its size equals the depth; the top is then the parent. Attach
 * as the left child if free, otherwise the right child, and push the node.
 *
 * Time:  O(n) - each character and node is processed a constant number of times.
 * Space: O(h) - the stack holds at most one path.
 */
class Solution {
public:
    TreeNode* recoverFromPreorder(string traversal) {
        vector<TreeNode*> path;
        size_t i = 0, n = traversal.size();
        while (i < n) {
            int depth = 0;
            while (i < n && traversal[i] == '-') { ++depth; ++i; }
            int val = 0;
            while (i < n && isdigit(static_cast<unsigned char>(traversal[i])))
                val = val * 10 + (traversal[i++] - '0');

            TreeNode* node = new TreeNode(val);
            while ((int)path.size() > depth) path.pop_back();
            if (!path.empty()) {
                if (!path.back()->left) path.back()->left = node;
                else path.back()->right = node;
            }
            path.push_back(node);
        }
        return path.empty() ? nullptr : path.front();
    }
};
