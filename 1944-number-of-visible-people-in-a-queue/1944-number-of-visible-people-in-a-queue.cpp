/*
 * Approach: Scan right to left with a decreasing monotonic stack of heights.
 * Person i sees every shorter person it pops (each blocks nobody taller), plus
 * the first person at least as tall, if one remains on the stack.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    vector<int> canSeePersonsCount(vector<int>& heights) {
        int n = heights.size();
        vector<int> answer(n, 0);
        vector<int> st;
        for (int i = n - 1; i >= 0; --i) {
            while (!st.empty() && st.back() < heights[i]) {
                ++answer[i];
                st.pop_back();
            }
            if (!st.empty()) ++answer[i];
            st.push_back(heights[i]);
        }
        return answer;
    }
};
