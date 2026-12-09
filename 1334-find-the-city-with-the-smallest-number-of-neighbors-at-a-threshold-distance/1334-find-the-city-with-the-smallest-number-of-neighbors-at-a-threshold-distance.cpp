/*
 * Approach: Floyd-Warshall gives all-pairs shortest distances. For each city
 * count how many other cities are within distanceThreshold; keep the city
 * with the smallest count, preferring the larger index on ties (iterate in
 * increasing order and use <=).
 *
 * Time:  O(n^3)
 * Space: O(n^2)
 */
class Solution {
public:
    int findTheCity(int n, vector<vector<int>>& edges, int distanceThreshold) {
        const int INF = 1e9;
        vector<vector<int>> dist(n, vector<int>(n, INF));
        for (int i = 0; i < n; ++i) dist[i][i] = 0;
        for (auto& e : edges) {
            dist[e[0]][e[1]] = min(dist[e[0]][e[1]], e[2]);
            dist[e[1]][e[0]] = min(dist[e[1]][e[0]], e[2]);
        }
        for (int via = 0; via < n; ++via)
            for (int i = 0; i < n; ++i) {
                if (dist[i][via] == INF) continue;
                for (int j = 0; j < n; ++j)
                    if (dist[via][j] != INF)
                        dist[i][j] = min(dist[i][j], dist[i][via] + dist[via][j]);
            }
        int answer = -1, fewest = INT_MAX;
        for (int i = 0; i < n; ++i) {
            int reachable = 0;
            for (int j = 0; j < n; ++j)
                if (i != j && dist[i][j] <= distanceThreshold) ++reachable;
            if (reachable <= fewest) {
                fewest = reachable;
                answer = i;
            }
        }
        return answer;
    }
};
