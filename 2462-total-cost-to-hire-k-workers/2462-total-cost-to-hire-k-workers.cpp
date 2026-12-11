/*
 * Approach: Two min-heaps, one over the first `candidates` workers and one
 * over the last `candidates` (without overlap). Each round hire the cheaper
 * heap top (left wins ties, as it has the smaller index) and refill that heap
 * from the untouched middle using two pointers.
 *
 * Time:  O((k + candidates) log candidates)
 * Space: O(candidates)
 */
class Solution {
public:
    long long totalCost(vector<int>& costs, int k, int candidates) {
        priority_queue<int, vector<int>, greater<int>> left, right;
        int i = 0, j = (int)costs.size() - 1;
        for (int c = 0; c < candidates && i <= j; ++c) left.push(costs[i++]);
        for (int c = 0; c < candidates && i <= j; ++c) right.push(costs[j--]);

        long long total = 0;
        while (k--) {
            bool takeLeft = right.empty() ||
                            (!left.empty() && left.top() <= right.top());
            if (takeLeft) {
                total += left.top();
                left.pop();
                if (i <= j) left.push(costs[i++]);
            } else {
                total += right.top();
                right.pop();
                if (i <= j) right.push(costs[j--]);
            }
        }
        return total;
    }
};
