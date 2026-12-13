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
 * Approach: Two passes over prefix sums, starting from a dummy node with
 * value 0. The first pass records the LAST node at which each prefix sum
 * occurs. In the second pass, each node's next pointer jumps to the node after
 * the last occurrence of its own prefix sum, which skips every zero-sum
 * stretch in between.
 *
 * Time:  O(n)
 * Space: O(n) for the hash map
 */
class Solution {
public:
    ListNode* removeZeroSumSublists(ListNode* head) {
        ListNode dummy(0, head);
        unordered_map<int, ListNode*> last;
        int sum = 0;
        for (ListNode* p = &dummy; p; p = p->next) {
            sum += p->val;
            last[sum] = p;
        }
        sum = 0;
        for (ListNode* p = &dummy; p; p = p->next) {
            sum += p->val;
            p->next = last[sum]->next;
        }
        return dummy.next;
    }
};
