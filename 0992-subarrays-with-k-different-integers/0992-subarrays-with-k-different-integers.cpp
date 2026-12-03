/*
 * Approach: exactly(k) = atMost(k) - atMost(k - 1). atMost(k) is a sliding
 * window: extend the right end, shrink the left while there are more than
 * k distinct values, and add the window length for each right end.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int subarraysWithKDistinct(vector<int>& nums, int k) {
        return atMost(nums, k) - atMost(nums, k - 1);
    }

private:
    int atMost(const vector<int>& nums, int k) {
        if (k <= 0) return 0;
        vector<int> cnt(nums.size() + 1, 0);
        int distinct = 0, left = 0, total = 0;
        for (int right = 0; right < (int)nums.size(); ++right) {
            if (cnt[nums[right]]++ == 0) ++distinct;
            while (distinct > k)
                if (--cnt[nums[left++]] == 0) --distinct;
            total += right - left + 1;
        }
        return total;
    }
};
