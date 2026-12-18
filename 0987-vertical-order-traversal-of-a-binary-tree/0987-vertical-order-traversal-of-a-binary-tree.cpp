/*
 * Approach: DFS recording (col, row, val) for every node, sort the triples,
 * then group consecutive entries with the same column. Sorting handles the
 * row ordering and the value tie-break in one go.
 * Time: O(n log n), Space: O(n).
 */
class Solution {
    vector<array<int, 3>> nodes; // {col, row, val}

    void dfs(TreeNode* t, int row, int col) {
        if (!t) return;
        nodes.push_back({col, row, t->val});
        dfs(t->left, row + 1, col - 1);
        dfs(t->right, row + 1, col + 1);
    }

public:
    vector<vector<int>> verticalTraversal(TreeNode* root) {
        nodes.clear();
        dfs(root, 0, 0);
        sort(nodes.begin(), nodes.end());

        vector<vector<int>> res;
        for (size_t i = 0; i < nodes.size(); ++i) {
            if (i == 0 || nodes[i][0] != nodes[i - 1][0]) res.emplace_back();
            res.back().push_back(nodes[i][2]);
        }
        return res;
    }
};
