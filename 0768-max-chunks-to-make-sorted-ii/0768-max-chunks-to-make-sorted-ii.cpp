/*
 * Approach: Monotonic stack of chunk maxima. Scan left to right; when a value
 * is at least the top, it starts a new chunk. When it is smaller, it must
 * merge with every earlier chunk whose maximum exceeds it, so pop those and
 * push back the largest maximum among them. The stack size is the answer.
 * Time: O(n), Space: O(n)
 */
class Solution {
public:
    int maxChunksToSorted(vector<int>& arr) {
        vector<int> st;
        for (int x : arr) {
            if (st.empty() || x >= st.back()) {
                st.push_back(x);
                continue;
            }
            int top = st.back();
            while (!st.empty() && st.back() > x) st.pop_back();
            st.push_back(top);
        }
        return st.size();
    }
};
