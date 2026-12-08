/*
 * Approach: keep the set of OR values of all subarrays ending at the current
 * index. Extending them by arr[i] can only add bits, so the set holds at most
 * ~32 distinct values. Union every such set into the answer set.
 *
 * Time:  O(n * 32)
 * Space: O(n * 32) worst case for the answer set
 */
class Solution {
public:
    int subarrayBitwiseORs(vector<int>& arr) {
        unordered_set<int> all;
        vector<int> cur;
        for (int x : arr) {
            vector<int> next{x};
            for (int v : cur) {
                int w = v | x;
                if (w != next.back()) next.push_back(w);
            }
            for (int v : next) all.insert(v);
            cur.swap(next);
        }
        return (int)all.size();
    }
};
