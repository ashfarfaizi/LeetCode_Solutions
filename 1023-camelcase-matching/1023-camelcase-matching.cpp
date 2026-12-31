/*
 * Approach: Two pointers per query. Walk the query; when its character
 * equals the next pattern character, advance in the pattern. Any other
 * character is allowed only if it is lowercase (an inserted letter). The
 * query matches when the whole pattern was consumed.
 *
 * Time:  O(sum of query lengths).
 * Space: O(1) - besides the output array.
 */
class Solution {
public:
    vector<bool> camelMatch(vector<string>& queries, string pattern) {
        vector<bool> ans;
        ans.reserve(queries.size());
        for (const string& q : queries) ans.push_back(matches(q, pattern));
        return ans;
    }

private:
    bool matches(const string& q, const string& p) {
        size_t j = 0;
        for (char c : q) {
            if (j < p.size() && c == p[j]) ++j;
            else if (isupper(static_cast<unsigned char>(c))) return false;
        }
        return j == p.size();
    }
};
