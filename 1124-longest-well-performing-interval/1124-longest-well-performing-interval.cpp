/*
 * Approach: Score +1 for a tiring day and -1 otherwise, and track the prefix
 * score s. If s > 0 the whole prefix works. Otherwise the best interval ending
 * here starts right after the first index where the prefix was s - 1 (prefix
 * scores move by 1, so s - 1 is reached before any smaller value). Store the
 * first index of every prefix score in a hash map.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    int longestWPI(vector<int>& hours) {
        unordered_map<int, int> first;
        int s = 0, best = 0;
        for (int i = 0; i < (int)hours.size(); ++i) {
            s += hours[i] > 8 ? 1 : -1;
            if (s > 0) {
                best = i + 1;
            } else {
                if (!first.count(s)) first[s] = i;
                auto it = first.find(s - 1);
                if (it != first.end()) best = max(best, i - it->second);
            }
        }
        return best;
    }
};
