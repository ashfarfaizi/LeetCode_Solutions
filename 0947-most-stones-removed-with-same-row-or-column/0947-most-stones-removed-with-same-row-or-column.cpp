/*
 * Approach: union-find over rows and columns. Each stone unions its row node
 * with its column node (columns offset so they never collide with rows). Every
 * connected component can be reduced to a single stone, so the answer is
 * stones - number of components.
 *
 * Time:  O(n * alpha(n))
 * Space: O(n)
 */
class Solution {
public:
    int removeStones(vector<vector<int>>& stones) {
        components_ = 0;
        parent_.clear();
        for (auto& s : stones) unite(s[0], s[1] + 10001);
        return (int)stones.size() - components_;
    }

private:
    unordered_map<int, int> parent_;
    int components_ = 0;

    int find(int x) {
        auto it = parent_.find(x);
        if (it == parent_.end()) {
            parent_[x] = x;
            ++components_;
            return x;
        }
        if (it->second != x) it->second = find(it->second);
        return parent_[x];
    }

    void unite(int a, int b) {
        int ra = find(a), rb = find(b);
        if (ra != rb) {
            parent_[ra] = rb;
            --components_;
        }
    }
};
