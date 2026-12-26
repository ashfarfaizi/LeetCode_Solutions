/*
 * Approach: Count in-degrees; any node with two parents fails. Exactly one
 * node must have in-degree 0 (the root). Then BFS from the root and make
 * sure every node is reached exactly once (rules out cycles and forests).
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    bool validateBinaryTreeNodes(int n, vector<int>& leftChild, vector<int>& rightChild) {
        vector<int> indeg(n, 0);
        for (int i = 0; i < n; ++i) {
            for (int c : {leftChild[i], rightChild[i]}) {
                if (c != -1 && ++indeg[c] > 1) return false;
            }
        }
        int root = -1;
        for (int i = 0; i < n; ++i) {
            if (indeg[i] == 0) {
                if (root != -1) return false;
                root = i;
            }
        }
        if (root == -1) return false;
        vector<bool> seen(n, false);
        queue<int> q;
        q.push(root);
        seen[root] = true;
        int visited = 0;
        while (!q.empty()) {
            int u = q.front(); q.pop();
            ++visited;
            for (int c : {leftChild[u], rightChild[u]}) {
                if (c == -1) continue;
                if (seen[c]) return false;
                seen[c] = true;
                q.push(c);
            }
        }
        return visited == n;
    }
};
