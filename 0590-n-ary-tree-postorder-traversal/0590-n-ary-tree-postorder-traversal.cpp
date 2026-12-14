/*
 * Approach: Iterative. Visit nodes in "root, then children right-to-left"
 * order using a stack (children pushed left to right), then reverse the
 * result — that yields children left-to-right followed by the root.
 *
 * Time:  O(n)
 * Space: O(n)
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
    vector<int> postorder(Node* root) {
        vector<int> out;
        if (!root) return out;
        stack<Node*> st;
        st.push(root);
        while (!st.empty()) {
            Node* node = st.top();
            st.pop();
            out.push_back(node->val);
            for (Node* child : node->children) st.push(child);
        }
        reverse(out.begin(), out.end());
        return out;
    }
};
