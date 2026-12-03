/*
 * Approach: Parse each entry into a count and a domain, then walk the domain
 * from left to right; every suffix after a '.' (plus the full name) gets the
 * count added in a hash map. Emit "count domain" strings at the end.
 * Time: O(total characters)  Space: O(number of distinct subdomains)
 */
class Solution {
public:
    vector<string> subdomainVisits(vector<string>& cpdomains) {
        unordered_map<string, int> visits;
        for (const string& cp : cpdomains) {
            size_t sp = cp.find(' ');
            int count = stoi(cp.substr(0, sp));
            string domain = cp.substr(sp + 1);
            visits[domain] += count;
            for (size_t i = 0; i < domain.size(); ++i)
                if (domain[i] == '.') visits[domain.substr(i + 1)] += count;
        }
        vector<string> res;
        for (auto& [d, c] : visits) res.push_back(to_string(c) + " " + d);
        return res;
    }
};
