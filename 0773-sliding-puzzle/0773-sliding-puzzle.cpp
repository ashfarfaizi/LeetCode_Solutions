/*
 * Approach: BFS over board states. The 2x3 board is flattened into a
 * 6-character string; the empty tile '0' swaps with its neighbours (given by
 * a fixed adjacency table for indices 0..5). The first time BFS reaches
 * "123450" gives the minimum number of moves. There are only 6!/2 = 360
 * reachable states, so unsolvable boards end with -1 quickly.
 *
 * Time:  O(6! * 6)
 * Space: O(6!)
 */
class Solution {
public:
    int slidingPuzzle(vector<vector<int>>& board) {
        static const vector<vector<int>> adj = {
            {1, 3}, {0, 2, 4}, {1, 5}, {0, 4}, {1, 3, 5}, {2, 4}};
        const string goal = "123450";

        string start;
        for (auto& row : board)
            for (int v : row) start += char('0' + v);

        queue<string> q;
        unordered_set<string> seen{start};
        q.push(start);
        for (int moves = 0; !q.empty(); ++moves) {
            for (int sz = q.size(); sz > 0; --sz) {
                string cur = q.front();
                q.pop();
                if (cur == goal) return moves;
                int z = cur.find('0');
                for (int nb : adj[z]) {
                    string next = cur;
                    swap(next[z], next[nb]);
                    if (seen.insert(next).second) q.push(next);
                }
            }
        }
        return -1;
    }
};
