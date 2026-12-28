/*
 * Approach: Let need = total % p. We want the shortest subarray whose sum
 * is congruent to need mod p. Track the latest index of every prefix sum
 * mod p; at position i look up (prefix - need) mod p.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int minSubarray(vector<int>& nums, int p) {
        long long total = 0;
        for (int x : nums) total += x;
        int need = total % p;
        if (need == 0) return 0;
        unordered_map<int, int> last;
        last[0] = -1;
        int n = nums.size(), best = n;
        long long pre = 0;
        for (int i = 0; i < n; ++i) {
            pre = (pre + nums[i]) % p;
            int want = (int)((pre - need + p) % p);
            auto it = last.find(want);
            if (it != last.end()) best = min(best, i - it->second);
            last[(int)pre] = i;
        }
        return best == n ? -1 : best;
    }
};
