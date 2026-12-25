/*
 * Approach: Bitmask DP over covered skills. Map each required skill to a bit
 * (at most 16). dp[mask] holds the smallest team covering exactly `mask`
 * reachable so far; for every state and person, try extending the team.
 * Store teams as 64-bit people bitsets to keep transitions cheap.
 * Time: O(2^m * p)  Space: O(2^m)
 */
class Solution {
public:
    vector<int> smallestSufficientTeam(vector<string>& req_skills,
                                       vector<vector<string>>& people) {
        int m = req_skills.size(), p = people.size();
        unordered_map<string, int> id;
        for (int i = 0; i < m; ++i) id[req_skills[i]] = i;

        vector<int> skill(p, 0);
        for (int i = 0; i < p; ++i)
            for (auto& s : people[i]) skill[i] |= 1 << id[s];

        int full = (1 << m) - 1;
        vector<long long> team(1 << m, 0);
        vector<int> size(1 << m, INT_MAX);
        size[0] = 0;
        for (int mask = 0; mask <= full; ++mask) {
            if (size[mask] == INT_MAX) continue;
            for (int i = 0; i < p; ++i) {
                int next = mask | skill[i];
                if (next != mask && size[mask] + 1 < size[next]) {
                    size[next] = size[mask] + 1;
                    team[next] = team[mask] | (1LL << i);
                }
            }
        }

        vector<int> ans;
        for (int i = 0; i < p; ++i)
            if (team[full] >> i & 1) ans.push_back(i);
        return ans;
    }
};
