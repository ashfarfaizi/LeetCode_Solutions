/*
 * Approach: Brute force over [left, right]. For each number, peel off digits
 * with % 10; reject it as soon as a digit is 0 or does not divide the number.
 *
 * Time:  O((right - left) * log10(right))
 * Space: O(1) extra (besides the output)
 */
class Solution {
    static bool selfDividing(int n) {
        for (int x = n; x > 0; x /= 10) {
            int d = x % 10;
            if (d == 0 || n % d != 0) return false;
        }
        return true;
    }

public:
    vector<int> selfDividingNumbers(int left, int right) {
        vector<int> result;
        for (int n = left; n <= right; ++n)
            if (selfDividing(n)) result.push_back(n);
        return result;
    }
};
