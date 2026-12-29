/*
 * Approach: DFS. From every tree node try to match the list going downward
 * (match() walks list and tree together). If any starting node matches the
 * whole list, the answer is true.
 * Time: O(n * m) worst case (n tree nodes, m list nodes)  Space: O(h)
 */
class Solution {
    bool match(ListNode* head, TreeNode* node) {
        if (!head) return true;
        if (!node || node->val != head->val) return false;
        return match(head->next, node->left) || match(head->next, node->right);
    }
public:
    bool isSubPath(ListNode* head, TreeNode* root) {
        if (!root) return false;
        return match(head, root) || isSubPath(head, root->left) ||
               isSubPath(head, root->right);
    }
};
