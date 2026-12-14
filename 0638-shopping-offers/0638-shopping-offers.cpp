/*
 * Approach: DFS with memoization over the remaining needs vector. The base
 * cost is buying everything at unit price; then try every offer that does not
 * overshoot any remaining need and recurse on the reduced needs. With at most
 * 6 items and needs <= 10, the state space is small.
 *
 * Time:  O(S * m * k) where S = distinct need states, m = offers, k = items
 * Space: O(S) for the memo
 */
class Solution {
    map<vector<int>, int> memo;

    int solve(const vector<int>& price, const vector<vector<int>>& special, vector<int>& needs) {
        auto it = memo.find(needs);
        if (it != memo.end()) return it->second;
        int k = (int)needs.size();
        int best = 0;
        for (int i = 0; i < k; ++i) best += needs[i] * price[i];
        for (const auto& offer : special) {
            bool ok = true;
            for (int i = 0; i < k && ok; ++i) ok = offer[i] <= needs[i];
            if (!ok) continue;
            for (int i = 0; i < k; ++i) needs[i] -= offer[i];
            best = min(best, offer[k] + solve(price, special, needs));
            for (int i = 0; i < k; ++i) needs[i] += offer[i];
        }
        return memo[needs] = best;
    }

public:
    int shoppingOffers(vector<int>& price, vector<vector<int>>& special, vector<int>& needs) {
        memo.clear();
        return solve(price, special, needs);
    }
};
