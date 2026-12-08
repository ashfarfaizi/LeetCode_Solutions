/*
 * Approach: sort the products once. For each prefix of searchWord, binary
 * search (lower_bound) for the first product >= prefix; the next up to three
 * products that still start with the prefix are the suggestions. The search
 * start only moves forward as the prefix grows.
 *
 * Time:  O(n log n * L + m * (log n * L))  where L is the max word length
 * Space: O(1) extra besides the sorted input and the output
 */
class Solution {
public:
    vector<vector<string>> suggestedProducts(vector<string>& products, string searchWord) {
        sort(products.begin(), products.end());
        vector<vector<string>> result;
        string prefix;
        auto start = products.begin();
        for (char c : searchWord) {
            prefix += c;
            start = lower_bound(start, products.end(), prefix);
            vector<string> picks;
            for (auto it = start; it != products.end() && picks.size() < 3; ++it) {
                if (it->compare(0, prefix.size(), prefix) != 0) break;
                picks.push_back(*it);
            }
            result.push_back(move(picks));
        }
        return result;
    }
};
