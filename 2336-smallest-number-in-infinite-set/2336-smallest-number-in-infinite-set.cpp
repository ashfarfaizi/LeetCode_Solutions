/*
 * Approach: Everything >= next is still in the set implicitly. Numbers below
 * next that were added back are kept in an ordered set. popSmallest takes the
 * set's minimum if any, otherwise returns next++.
 *
 * Time:  O(log m) per operation, m = numbers added back
 * Space: O(m)
 */
class SmallestInfiniteSet {
    int next = 1;
    set<int> addedBack;
public:
    SmallestInfiniteSet() {}

    int popSmallest() {
        if (!addedBack.empty()) {
            int x = *addedBack.begin();
            addedBack.erase(addedBack.begin());
            return x;
        }
        return next++;
    }

    void addBack(int num) {
        if (num < next) addedBack.insert(num);
    }
};
