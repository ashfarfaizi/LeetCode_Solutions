/*
 * Approach: copy values into an array, then a monotonic decreasing stack of
 * indices: each new value resolves every smaller value waiting on the stack.
 * Time: O(n)   Space: O(n)
 */
/**
 * Definition for singly-linked list.
 * struct ListNode {
 *     int val;
 *     ListNode *next;
 *     ListNode() : val(0), next(nullptr) {}
 *     ListNode(int x) : val(x), next(nullptr) {}
 *     ListNode(int x, ListNode *next) : val(x), next(next) {}
 * };
 */
class Solution {
public:
    vector<int> nextLargerNodes(ListNode* head) {
        vector<int> vals;
        for (ListNode* p = head; p; p = p->next) vals.push_back(p->val);
        vector<int> ans(vals.size(), 0);
        stack<int> st;
        for (int i = 0; i < (int)vals.size(); i++) {
            while (!st.empty() && vals[st.top()] < vals[i]) {
                ans[st.top()] = vals[i];
                st.pop();
            }
            st.push(i);
        }
        return ans;
    }
};
