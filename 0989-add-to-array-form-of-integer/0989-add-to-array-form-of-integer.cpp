/*
 * Approach: Treat k itself as the running carry. Walk the digits from the
 * least significant end, adding k's contribution and keeping k / 10 as the
 * new carry; keep emitting digits while k is non-zero. Reverse at the end.
 *
 * Time:  O(max(n, log k)) - one step per output digit.
 * Space: O(max(n, log k)) - the result array.
 */
class Solution {
public:
    vector<int> addToArrayForm(vector<int>& num, int k) {
        vector<int> result;
        for (int i = static_cast<int>(num.size()) - 1; i >= 0 || k > 0; --i) {
            if (i >= 0) k += num[i];
            result.push_back(k % 10);
            k /= 10;
        }
        reverse(result.begin(), result.end());
        return result;
    }
};
