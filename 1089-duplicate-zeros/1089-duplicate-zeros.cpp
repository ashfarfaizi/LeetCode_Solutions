/*
 * Approach: Count the zeros to know how far each element would shift in an
 * unbounded array. Walk backwards with a read index i and a virtual write
 * index j = i + (zeros seen up to i); only positions j < n are actually
 * written. A zero is written twice (at j and j-1), so nothing is overwritten
 * before it has been read.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    void duplicateZeros(vector<int>& arr) {
        int n = arr.size();
        int zeros = count(arr.begin(), arr.end(), 0);
        for (int i = n - 1, j = n + zeros - 1; i >= 0; --i, --j) {
            if (j < n) arr[j] = arr[i];
            if (arr[i] == 0) {
                --j;
                if (j < n) arr[j] = 0;
            }
        }
    }
};
