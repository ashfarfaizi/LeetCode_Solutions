/*
 * Approach: Rabbits answering x belong to groups of size x + 1. If c rabbits
 * answered x, they need ceil(c / (x + 1)) such groups, each contributing
 * x + 1 rabbits. Count answers with a hash map and sum over the groups.
 * Time: O(n)  Space: O(n)
 */
class Solution {
public:
    int numRabbits(vector<int>& answers) {
        unordered_map<int, int> cnt;
        for (int a : answers) ++cnt[a];
        int total = 0;
        for (auto& [x, c] : cnt) {
            int g = x + 1;
            total += (c + g - 1) / g * g;
        }
        return total;
    }
};
