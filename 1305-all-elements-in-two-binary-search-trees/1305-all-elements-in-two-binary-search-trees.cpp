/*
 * Approach: Run two iterative inorder traversals in lockstep using explicit
 * stacks, always emitting the smaller of the two current values (a lazy
 * merge of two sorted streams).
 * Time: O(n + m)  Space: O(h1 + h2) besides the output
 */
class Solution {
    static void pushLeft(stack<TreeNode*>& st, TreeNode* node) {
        while (node) { st.push(node); node = node->left; }
    }
public:
    vector<int> getAllElements(TreeNode* root1, TreeNode* root2) {
        stack<TreeNode*> a, b;
        pushLeft(a, root1);
        pushLeft(b, root2);
        vector<int> out;
        while (!a.empty() || !b.empty()) {
            stack<TreeNode*>* src;
            if (b.empty() || (!a.empty() && a.top()->val <= b.top()->val)) src = &a;
            else src = &b;
            TreeNode* node = src->top();
            src->pop();
            out.push_back(node->val);
            pushLeft(*src, node->right);
        }
        return out;
    }
};
