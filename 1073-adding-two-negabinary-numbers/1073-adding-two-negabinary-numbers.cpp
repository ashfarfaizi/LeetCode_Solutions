/*
 * Approach: Schoolbook addition from the least significant digit, but in base
 * -2. With digit sum s = a + b + carry, the output digit is s & 1 and the new
 * carry is -(s >> 1), because a carry of 2 units at position i equals -1 unit
 * at position i+1 in base -2. Finally strip leading zeros.
 *
 * Time:  O(max(n, m))
 * Space: O(max(n, m)) for the result.
 */
class Solution {
public:
    vector<int> addNegabinary(vector<int>& arr1, vector<int>& arr2) {
        int i = (int)arr1.size() - 1, j = (int)arr2.size() - 1, carry = 0;
        vector<int> res;
        while (i >= 0 || j >= 0 || carry != 0) {
            int s = carry;
            if (i >= 0) s += arr1[i--];
            if (j >= 0) s += arr2[j--];
            res.push_back(s & 1);
            carry = -(s >> 1);
        }
        while (res.size() > 1 && res.back() == 0) res.pop_back();
        reverse(res.begin(), res.end());
        return res;
    }
};
