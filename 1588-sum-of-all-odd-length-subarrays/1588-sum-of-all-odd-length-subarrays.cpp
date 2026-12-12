/*
 * Approach: Count how many odd-length subarrays contain arr[i]. There are
 * (i + 1) choices of start and (n - i) choices of end, giving
 * (i + 1) * (n - i) subarrays in total; ceil of half of them have odd
 * length. Add arr[i] times that count.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int sumOddLengthSubarrays(vector<int>& arr) {
        int n = arr.size(), sum = 0;
        for (int i = 0; i < n; ++i) {
            int total = (i + 1) * (n - i);
            sum += arr[i] * ((total + 1) / 2);
        }
        return sum;
    }
};
