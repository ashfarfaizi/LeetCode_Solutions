/*
 * Approach: Bit trick. Row n is a prefix of the Thue-Morse sequence: the
 * k-th symbol (1-indexed) equals the parity of the number of 1 bits in k-1,
 * since each step down the tree to a right child flips the symbol. The row
 * number does not change the answer as long as k fits in it.
 *
 * Time:  O(1)
 * Space: O(1)
 */
class Solution {
public:
    int kthGrammar(int n, int k) {
        (void)n;
        return __builtin_popcount(k - 1) & 1;
    }
};
