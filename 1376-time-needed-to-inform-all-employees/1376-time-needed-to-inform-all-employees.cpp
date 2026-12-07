/*
 * Approach: The manager array defines a tree rooted at headID. Build child
 * lists and BFS from the head, carrying the time at which each employee
 * hears the news (parent's time + parent's informTime). The answer is the
 * largest such time.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    int numOfMinutes(int n, int headID, vector<int>& manager, vector<int>& informTime) {
        vector<vector<int>> reports(n);
        for (int i = 0; i < n; ++i)
            if (manager[i] != -1) reports[manager[i]].push_back(i);

        int best = 0;
        queue<pair<int, int>> q;  // employee, time they were informed
        q.push({headID, 0});
        while (!q.empty()) {
            auto [emp, t] = q.front();
            q.pop();
            best = max(best, t);
            for (int r : reports[emp]) q.push({r, t + informTime[emp]});
        }
        return best;
    }
};
