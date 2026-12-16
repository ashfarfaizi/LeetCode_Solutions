/*
 * Approach: Dijkstra with a minimax path cost. The cost of reaching a cell
 * is the largest step taken so far, so relax a neighbour with
 * max(cost[cell], |height difference|). The first time the target is
 * popped from the min-heap its cost is optimal.
 *
 * Time:  O(m * n * log(m * n))
 * Space: O(m * n)
 */
class Solution {
public:
    int minimumEffortPath(vector<vector<int>>& heights) {
        int m = heights.size(), n = heights[0].size();
        vector<int> dist(m * n, INT_MAX);
        using State = pair<int, int>;  // (effort, cell index)
        priority_queue<State, vector<State>, greater<State>> pq;
        dist[0] = 0;
        pq.push({0, 0});
        const int dr[4] = {1, -1, 0, 0};
        const int dc[4] = {0, 0, 1, -1};
        while (!pq.empty()) {
            auto [effort, cell] = pq.top();
            pq.pop();
            if (effort > dist[cell]) continue;
            if (cell == m * n - 1) return effort;
            int r = cell / n, c = cell % n;
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= m || nc < 0 || nc >= n) continue;
                int next = max(effort, abs(heights[nr][nc] - heights[r][c]));
                if (next < dist[nr * n + nc]) {
                    dist[nr * n + nc] = next;
                    pq.push({next, nr * n + nc});
                }
            }
        }
        return 0;
    }
};
