/*
 * Approach: Singly linked list with a sentinel (dummy) head and a size
 * counter. The sentinel removes all head-of-list special cases: to touch
 * index i we walk to the node just before it (i steps from the sentinel).
 *
 * Time:  O(index) for get / addAtIndex / deleteAtIndex, O(1) addAtHead,
 *        O(n) addAtTail
 * Space: O(n)
 */
class MyLinkedList {
    struct Node {
        int val;
        Node* next;
        Node(int v, Node* n = nullptr) : val(v), next(n) {}
    };
    Node* dummy;
    int size = 0;

    Node* before(int index) {  // node preceding position `index`
        Node* cur = dummy;
        for (int i = 0; i < index; ++i) cur = cur->next;
        return cur;
    }

public:
    MyLinkedList() : dummy(new Node(0)) {}

    ~MyLinkedList() {
        while (dummy) {
            Node* nxt = dummy->next;
            delete dummy;
            dummy = nxt;
        }
    }

    int get(int index) {
        if (index < 0 || index >= size) return -1;
        return before(index)->next->val;
    }

    void addAtHead(int val) { addAtIndex(0, val); }

    void addAtTail(int val) { addAtIndex(size, val); }

    void addAtIndex(int index, int val) {
        if (index < 0 || index > size) return;
        Node* prev = before(index);
        prev->next = new Node(val, prev->next);
        ++size;
    }

    void deleteAtIndex(int index) {
        if (index < 0 || index >= size) return;
        Node* prev = before(index);
        Node* victim = prev->next;
        prev->next = victim->next;
        delete victim;
        --size;
    }
};
