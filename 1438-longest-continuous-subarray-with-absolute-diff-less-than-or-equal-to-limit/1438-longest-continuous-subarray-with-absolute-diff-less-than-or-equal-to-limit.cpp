/*
 * Approach: sliding window with two monotonic deques holding the window's
 * running maximum (decreasing deque) and minimum (increasing deque). Extend
 * the window to the right; while max - min exceeds the limit, advance the
 * left edge and drop deque fronts that fall out of the window.
 *
 * Time:  O(n) - every index enters and leaves each deque at most once
 * Space: O(n)
 */
class Solution {
public:
    int longestSubarray(vector<int>& nums, int limit) {
        deque<int> maxq, minq;  // values
        int left = 0, best = 0;
        for (int right = 0; right < (int)nums.size(); ++right) {
            int x = nums[right];
            while (!maxq.empty() && maxq.back() < x) maxq.pop_back();
            while (!minq.empty() && minq.back() > x) minq.pop_back();
            maxq.push_back(x);
            minq.push_back(x);
            while (maxq.front() - minq.front() > limit) {
                if (nums[left] == maxq.front()) maxq.pop_front();
                if (nums[left] == minq.front()) minq.pop_front();
                ++left;
            }
            best = max(best, right - left + 1);
        }
        return best;
    }
};
