/*
 * Approach: Greedy. Generate Fibonacci numbers up to k, then repeatedly
 * subtract the largest one that still fits (Zeckendorf representation is
 * optimal).
 * Time: O(log k)  Space: O(log k)
 */
class Solution {
public:
    int findMinFibonacciNumbers(int k) {
        vector<int> fib = {1, 1};
        while (fib.back() <= k - fib[fib.size() - 2]) fib.push_back(fib.back() + fib[fib.size() - 2]);
        int count = 0;
        for (int i = (int)fib.size() - 1; i >= 0 && k > 0; --i) {
            if (fib[i] <= k) { k -= fib[i]; ++count; }
        }
        return count;
    }
};
