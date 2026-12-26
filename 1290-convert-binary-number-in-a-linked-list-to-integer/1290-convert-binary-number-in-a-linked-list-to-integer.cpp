/*
 * Approach: Walk the list, shifting the accumulated value left by one and
 * OR-ing in each node's bit.
 * Time: O(n)  Space: O(1)
 */
class Solution {
public:
    int getDecimalValue(ListNode* head) {
        int value = 0;
        for (ListNode* cur = head; cur; cur = cur->next)
            value = (value << 1) | cur->val;
        return value;
    }
};
