/*
 * Approach: Scan once with a frequency table. Each new occurrence of a
 * value pairs with every earlier occurrence, so add the current count
 * before incrementing it.
 * Time: O(n)  Space: O(1) (values are bounded by 100)
 */
class Solution {
public:
    int numIdenticalPairs(vector<int>& nums) {
        int freq[101] = {0};
        int pairs = 0;
        for (int x : nums) pairs += freq[x]++;
        return pairs;
    }
};
