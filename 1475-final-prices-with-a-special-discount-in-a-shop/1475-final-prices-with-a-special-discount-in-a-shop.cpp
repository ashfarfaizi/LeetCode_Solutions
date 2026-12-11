/*
 * Approach: Monotonic stack of indices with non-decreasing prices. When a
 * price arrives that is <= the price on top of the stack, it is the first
 * valid discount for that earlier item, so pop it and apply the discount.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    vector<int> finalPrices(vector<int>& prices) {
        vector<int> answer(prices);
        vector<int> st;
        for (int i = 0; i < (int)prices.size(); ++i) {
            while (!st.empty() && prices[st.back()] >= prices[i]) {
                answer[st.back()] -= prices[i];
                st.pop_back();
            }
            st.push_back(i);
        }
        return answer;
    }
};
