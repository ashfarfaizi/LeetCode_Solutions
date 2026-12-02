/*
 * Approach: Union-Find over the 26 letters. First union both sides of every
 * "==" equation, then check each "!=" equation: if its two sides ended up in
 * the same component, the system is contradictory.
 * Time: O(n * alpha(26))  Space: O(1)
 */
class Solution {
    int parent[26];
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
public:
    bool equationsPossible(vector<string>& equations) {
        iota(parent, parent + 26, 0);
        for (auto& e : equations)
            if (e[1] == '=') parent[find(e[0] - 'a')] = find(e[3] - 'a');
        for (auto& e : equations)
            if (e[1] == '!' && find(e[0] - 'a') == find(e[3] - 'a')) return false;
        return true;
    }
};
