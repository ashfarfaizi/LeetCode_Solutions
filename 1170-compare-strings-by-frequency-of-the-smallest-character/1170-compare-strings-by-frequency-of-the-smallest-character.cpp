/*
 * Approach: Words have length at most 10, so f(word) is in [1, 10]. Bucket the
 * words by f value and build suffix counts; each query then answers
 * "how many words have f > f(query)" with one lookup.
 *
 * Time:  O(total characters)
 * Space: O(1) besides the answer
 */
class Solution {
    static int f(const string& s) {
        char smallest = *min_element(s.begin(), s.end());
        return count(s.begin(), s.end(), smallest);
    }

public:
    vector<int> numSmallerByFrequency(vector<string>& queries, vector<string>& words) {
        vector<int> greater(12, 0);  // greater[k] = words with f >= k
        for (const string& w : words) ++greater[f(w)];
        for (int k = 10; k >= 0; --k) greater[k] += greater[k + 1];

        vector<int> res;
        res.reserve(queries.size());
        for (const string& q : queries) res.push_back(greater[f(q) + 1]);
        return res;
    }
};
