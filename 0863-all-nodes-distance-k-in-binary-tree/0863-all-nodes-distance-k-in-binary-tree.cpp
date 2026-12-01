/*
 * Approach: Record each node's parent with a DFS, turning the tree into an
 * undirected graph, then BFS outward from target for exactly k levels.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    vector<int> distanceK(TreeNode* root, TreeNode* target, int k) {
        unordered_map<TreeNode*, TreeNode*> parent;
        vector<TreeNode*> stk{root};
        parent[root] = nullptr;
        while (!stk.empty()) {
            TreeNode* node = stk.back(); stk.pop_back();
            for (TreeNode* c : {node->left, node->right})
                if (c) { parent[c] = node; stk.push_back(c); }
        }
        unordered_set<TreeNode*> seen{target};
        vector<TreeNode*> level{target};
        for (int d = 0; d < k && !level.empty(); ++d) {
            vector<TreeNode*> next;
            for (TreeNode* node : level)
                for (TreeNode* nb : {node->left, node->right, parent[node]})
                    if (nb && seen.insert(nb).second) next.push_back(nb);
            level.swap(next);
        }
        vector<int> res;
        for (TreeNode* node : level) res.push_back(node->val);
        return res;
    }
};
