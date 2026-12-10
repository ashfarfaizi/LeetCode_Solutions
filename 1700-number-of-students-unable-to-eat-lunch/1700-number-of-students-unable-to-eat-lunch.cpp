/*
 * Approach: the order of students in the queue does not matter, only how many
 * want each sandwich type. Walk the sandwich stack; when nobody left wants the
 * sandwich on top, everyone remaining is stuck.
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    int countStudents(vector<int>& students, vector<int>& sandwiches) {
        int want[2] = {0, 0};
        for (int s : students) ++want[s];
        for (size_t i = 0; i < sandwiches.size(); ++i) {
            if (want[sandwiches[i]] == 0) return sandwiches.size() - i;
            --want[sandwiches[i]];
        }
        return 0;
    }
};
