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
/*
 * Approach: Two pointers. Walk k-1 steps to find the k-th node from the
 * front, then advance a second pointer from the head in lockstep until the
 * first runner hits the tail; it lands on the k-th node from the back.
 * Swap the two values.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    ListNode* swapNodes(ListNode* head, int k) {
        ListNode* front = head;
        for (int i = 1; i < k; ++i) front = front->next;
        ListNode* runner = front;
        ListNode* back = head;
        while (runner->next) {
            runner = runner->next;
            back = back->next;
        }
        swap(front->val, back->val);
        return head;
    }
};
