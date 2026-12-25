/*
 * Approach: Union-Find. Swappable pairs connect indices into components; within
 * a component any permutation is reachable. Group indices by component, sort
 * each group's characters, and write them back in increasing index order.
 * Time: O(n log n + p * a(n))  Space: O(n)
 */
class Solution {
    vector<int> parent;
    int find(int x) {
        while (parent[x] != x) x = parent[x] = parent[parent[x]];
        return x;
    }

public:
    string smallestStringWithSwaps(string s, vector<vector<int>>& pairs) {
        int n = s.size();
        parent.resize(n);
        iota(parent.begin(), parent.end(), 0);
        for (auto& p : pairs) parent[find(p[0])] = find(p[1]);

        unordered_map<int, vector<int>> groups;
        for (int i = 0; i < n; ++i) groups[find(i)].push_back(i);

        for (auto& [root, idx] : groups) {
            string chars;
            for (int i : idx) chars += s[i];
            sort(chars.begin(), chars.end());
            for (int j = 0; j < (int)idx.size(); ++j) s[idx[j]] = chars[j];
        }
        return s;
    }
};
