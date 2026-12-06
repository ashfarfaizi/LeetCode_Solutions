/*
 * Approach: DFS from the root while keeping the root-to-node path as a
 * string. At each leaf, reverse the path (so it reads leaf -> root) and keep
 * the lexicographically smallest candidate. Comparing complete strings at the
 * leaves avoids the classic mistake of greedily picking the smaller child.
 *
 * Time:  O(n * h) - each leaf builds a string of length up to h.
 * Space: O(h)     - recursion depth and the current path.
 */
class Solution {
public:
    string smallestFromLeaf(TreeNode* root) {
        string path, best;
        bool found = false;
        dfs(root, path, best, found);
        return best;
    }

private:
    void dfs(TreeNode* node, string& path, string& best, bool& found) {
        if (!node) return;
        path.push_back(char('a' + node->val));

        if (!node->left && !node->right) {
            string candidate(path.rbegin(), path.rend());
            if (!found || candidate < best) {
                best = candidate;
                found = true;
            }
        } else {
            dfs(node->left, path, best, found);
            dfs(node->right, path, best, found);
        }

        path.pop_back();
    }
};
