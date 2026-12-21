#include <bits/stdc++.h>
using namespace std;

/**
 * Definition for a binary tree node.
 * struct TreeNode {
 *     int val;
 *     TreeNode *left;
 *     TreeNode *right;
 *     TreeNode() : val(0), left(nullptr), right(nullptr) {}
 *     TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
 *     TreeNode(int x, TreeNode *left, TreeNode *right) : val(x), left(left), right(right) {}
 * };
 */
class Solution {
public:
    int diameterOfBinaryTree(TreeNode* root) {
        if (!root) return 0;

        unordered_map<TreeNode*, int> subtreeHeight;
        stack<TreeNode*> st;
        TreeNode* curr = root;
        TreeNode* lastVisited = nullptr;
        int maxDiameter = 0;

        while (curr != nullptr || !st.empty()) {
            if (curr != nullptr) {
                st.push(curr);
                curr = curr->left;
            } else {
                TreeNode* peekNode = st.top();
                if (peekNode->right != nullptr && lastVisited != peekNode->right) {
                    curr = peekNode->right;
                } else {
                    int leftH = peekNode->left ? subtreeHeight[peekNode->left] : 0;
                    int rightH = peekNode->right ? subtreeHeight[peekNode->right] : 0;

                    maxDiameter = max(maxDiameter, leftH + rightH);
                    subtreeHeight[peekNode] = 1 + max(leftH, rightH);

                    lastVisited = peekNode;
                    st.pop();
                }
            }
        }

        return maxDiameter;
    }
};
