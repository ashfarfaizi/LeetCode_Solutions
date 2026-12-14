/*
 * Approach: Fixed-size ring buffer with a head index and an element count.
 * The front is buf[head]; the rear is buf[(head + size - 1) % cap]. Inserting
 * at the front moves head back one slot (mod cap); inserting at the rear
 * writes just past the last element.
 *
 * Time:  O(1) for every operation
 * Space: O(k)
 */
class MyCircularDeque {
    vector<int> buf;
    int head = 0, count = 0, cap;

public:
    MyCircularDeque(int k) : buf(k), cap(k) {}

    bool insertFront(int value) {
        if (isFull()) return false;
        head = (head - 1 + cap) % cap;
        buf[head] = value;
        ++count;
        return true;
    }

    bool insertLast(int value) {
        if (isFull()) return false;
        buf[(head + count) % cap] = value;
        ++count;
        return true;
    }

    bool deleteFront() {
        if (isEmpty()) return false;
        head = (head + 1) % cap;
        --count;
        return true;
    }

    bool deleteLast() {
        if (isEmpty()) return false;
        --count;
        return true;
    }

    int getFront() { return isEmpty() ? -1 : buf[head]; }

    int getRear() { return isEmpty() ? -1 : buf[(head + count - 1) % cap]; }

    bool isEmpty() { return count == 0; }

    bool isFull() { return count == cap; }
};
