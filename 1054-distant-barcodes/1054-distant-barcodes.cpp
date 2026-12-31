/*
 * Approach: Count frequencies, then lay values out by decreasing frequency
 * into the even indices first (0, 2, 4, ...) and wrap around to the odd
 * indices once the even ones run out. Because the most frequent value
 * occupies at most ceil(n/2) slots and is placed first, equal values never
 * end up adjacent.
 *
 * Time:  O(n log n) - sorting the distinct values by frequency.
 * Space: O(n) - counts and the result.
 */
class Solution {
public:
    vector<int> rearrangeBarcodes(vector<int>& barcodes) {
        unordered_map<int, int> freq;
        for (int b : barcodes) ++freq[b];

        vector<pair<int, int>> byFreq(freq.begin(), freq.end());
        sort(byFreq.begin(), byFreq.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });

        int n = barcodes.size();
        vector<int> res(n);
        int pos = 0;
        for (auto [val, cnt] : byFreq) {
            while (cnt-- > 0) {
                if (pos >= n) pos = 1;
                res[pos] = val;
                pos += 2;
            }
        }
        return res;
    }
};
