/*
 * Approach: Map each string of list1 to its index. Scan list2; for every
 * common string compute the index sum, resetting the answer when a strictly
 * smaller sum appears and appending on a tie.
 *
 * Time:  O(L1 + L2) string-hash operations
 * Space: O(L1)
 */
class Solution {
public:
    vector<string> findRestaurant(vector<string>& list1, vector<string>& list2) {
        unordered_map<string, int> pos;
        for (int i = 0; i < (int)list1.size(); ++i) pos[list1[i]] = i;
        vector<string> best;
        int bestSum = INT_MAX;
        for (int j = 0; j < (int)list2.size(); ++j) {
            auto it = pos.find(list2[j]);
            if (it == pos.end()) continue;
            int sum = it->second + j;
            if (sum < bestSum) {
                bestSum = sum;
                best = {list2[j]};
            } else if (sum == bestSum) {
                best.push_back(list2[j]);
            }
        }
        return best;
    }
};
