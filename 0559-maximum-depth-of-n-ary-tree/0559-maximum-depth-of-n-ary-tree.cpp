/*
 * Approach: Recursive DFS — a node's depth is 1 plus the largest depth among
 * its children (0 for an empty tree).
 *
 * Time:  O(n)
 * Space: O(h) recursion stack, h = tree height
 */
/*
// Definition for a Node.
class Node {
public:
    int val;
    vector<Node*> children;
};
*/
class Solution {
public:
    int maxDepth(Node* root) {
        if (!root) return 0;
        int best = 0;
        for (Node* child : root->children) best = max(best, maxDepth(child));
        return best + 1;
    }
};
