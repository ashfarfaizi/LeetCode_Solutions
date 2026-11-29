/*
 * Approach: simulate with a max-heap, popping the two heaviest stones each
 * round and pushing back their difference when it is non-zero.
 * Time: O(n log n)   Space: O(n)
 */
class Solution {
public:
    int lastStoneWeight(vector<int>& stones) {
        priority_queue<int> pq(stones.begin(), stones.end());
        while (pq.size() > 1) {
            int y = pq.top(); pq.pop();
            int x = pq.top(); pq.pop();
            if (y != x) pq.push(y - x);
        }
        return pq.empty() ? 0 : pq.top();
    }
};
