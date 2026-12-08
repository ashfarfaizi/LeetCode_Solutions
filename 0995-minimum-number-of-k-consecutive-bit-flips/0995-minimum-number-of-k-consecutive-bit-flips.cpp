/*
 * Approach: greedy left to right — the leftmost 0 must be fixed by a flip that
 * starts exactly there. Track the parity of active flips with a difference
 * marker: mark nums[i] (as 2) when a flip starts at i, and stop counting it
 * once the window passes i + k.
 *
 * Time:  O(n)
 * Space: O(1) extra (markers stored in nums)
 */
class Solution {
public:
    int minKBitFlips(vector<int>& nums, int k) {
        int n = (int)nums.size();
        int active = 0, flips = 0;
        for (int i = 0; i < n; ++i) {
            if (i >= k && nums[i - k] > 1) active ^= 1;
            if ((nums[i] & 1) == active) {
                if (i + k > n) return -1;
                nums[i] += 2;
                active ^= 1;
                ++flips;
            }
        }
        return flips;
    }
};
