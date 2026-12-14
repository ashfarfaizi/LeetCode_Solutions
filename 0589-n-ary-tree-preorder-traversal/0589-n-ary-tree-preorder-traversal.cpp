/*
 * Approach: Iterative with an explicit stack. Pop a node, record it, then
 * push its children in reverse so the leftmost child is processed next.
 *
 * Time:  O(n)
 * Space: O(n) for the stack in the worst case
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
    vector<int> preorder(Node* root) {
        vector<int> out;
        if (!root) return out;
        stack<Node*> st;
        st.push(root);
        while (!st.empty()) {
            Node* node = st.top();
            st.pop();
            out.push_back(node->val);
            for (auto it = node->children.rbegin(); it != node->children.rend(); ++it)
                st.push(*it);
        }
        return out;
    }
};
