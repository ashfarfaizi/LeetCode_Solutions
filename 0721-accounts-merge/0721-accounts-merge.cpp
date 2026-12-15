/*
 * Approach: Union-Find over account indices. The first account seen with a
 * given email "owns" it; any later account containing that email is unioned
 * with the owner. Afterwards, gather every email under its root account,
 * sort the emails, and prefix the root account's name.
 *
 * Time:  O(E log E) where E is the total number of emails (sorting dominates;
 *        DSU operations are near-constant)
 * Space: O(E)
 */
class Solution {
    vector<int> parent;

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

public:
    vector<vector<string>> accountsMerge(vector<vector<string>>& accounts) {
        int n = accounts.size();
        parent.resize(n);
        iota(parent.begin(), parent.end(), 0);

        unordered_map<string, int> owner;
        for (int i = 0; i < n; ++i) {
            for (int j = 1; j < (int)accounts[i].size(); ++j) {
                const string& email = accounts[i][j];
                auto it = owner.find(email);
                if (it == owner.end()) owner[email] = i;
                else parent[find(i)] = find(it->second);
            }
        }

        unordered_map<int, vector<string>> groups;
        for (auto& [email, idx] : owner) groups[find(idx)].push_back(email);

        vector<vector<string>> result;
        for (auto& [root, emails] : groups) {
            sort(emails.begin(), emails.end());
            vector<string> merged{accounts[root][0]};
            merged.insert(merged.end(), emails.begin(), emails.end());
            result.push_back(move(merged));
        }
        return result;
    }
};
