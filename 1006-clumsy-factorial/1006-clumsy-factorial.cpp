/*
 * Approach: Simulate with a stack. Push n, then for each next number apply
 * the cyclic operator: '*' and '/' combine with the stack top immediately
 * (they bind tighter), '+' pushes the number, '-' pushes its negation.
 * The answer is the sum of the stack.
 *
 * Time:  O(n) - one pass over the numbers n..1.
 * Space: O(n) - the stack of pending terms.
 */
class Solution {
public:
    int clumsy(int n) {
        vector<long long> st{n};
        int op = 0;
        for (int x = n - 1; x >= 1; --x, op = (op + 1) % 4) {
            switch (op) {
                case 0: st.back() *= x; break;
                case 1: st.back() /= x; break;
                case 2: st.push_back(x); break;
                default: st.push_back(-x); break;
            }
        }
        long long sum = 0;
        for (long long v : st) sum += v;
        return (int)sum;
    }
};
