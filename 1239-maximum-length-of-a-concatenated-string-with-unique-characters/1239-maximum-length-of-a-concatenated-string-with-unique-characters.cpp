/*
 * Approach: Bitmask subset building. Convert each word without internal
 * duplicates to a 26-bit mask. Keep the list of all achievable masks; for each
 * word, combine it with every existing mask it does not overlap.
 * Time: O(2^n) worst case (n <= 16)  Space: O(2^n)
 */
class Solution {
public:
    int maxLength(vector<string>& arr) {
        vector<int> masks{0};
        int best = 0;
        for (auto& w : arr) {
            int m = 0;
            bool ok = true;
            for (char c : w) {
                int bit = 1 << (c - 'a');
                if (m & bit) { ok = false; break; }
                m |= bit;
            }
            if (!ok) continue;
            int sz = masks.size();
            for (int i = 0; i < sz; ++i) {
                if (masks[i] & m) continue;
                int combined = masks[i] | m;
                masks.push_back(combined);
                best = max(best, __builtin_popcount(combined));
            }
        }
        return best;
    }
};
