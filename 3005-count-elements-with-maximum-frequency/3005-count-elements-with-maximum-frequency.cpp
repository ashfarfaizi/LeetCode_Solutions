/*
 * Approach: Counting. Values are small, so tally frequencies in an array,
 * track the maximum frequency, and sum the frequencies equal to it (that is
 * the number of elements belonging to the most frequent values).
 * Time: O(n)  Space: O(101)
 */
class Solution {
public:
    int maxFrequencyElements(vector<int>& nums) {
        int freq[101] = {};
        int best = 0, total = 0;
        for (int x : nums) {
            int f = ++freq[x];
            if (f > best) best = f, total = f;
            else if (f == best) total += f;
        }
        return total;
    }
};
