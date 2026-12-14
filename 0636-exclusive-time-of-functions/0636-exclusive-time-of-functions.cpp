/*
 * Approach: Stack of running function ids plus the timestamp at which the
 * current top began its latest uninterrupted stretch. On "start" at t, credit
 * the current top with (t - prev) and push. On "end" at t (inclusive), credit
 * the top with (t - prev + 1), pop, and set prev = t + 1.
 *
 * Time:  O(L) for L log entries
 * Space: O(n + depth of calls)
 */
class Solution {
public:
    vector<int> exclusiveTime(int n, vector<string>& logs) {
        vector<int> total(n, 0);
        stack<int> st;
        int prev = 0;
        for (const string& log : logs) {
            size_t c1 = log.find(':'), c2 = log.rfind(':');
            int id = stoi(log.substr(0, c1));
            bool isStart = log.compare(c1 + 1, c2 - c1 - 1, "start") == 0;
            int t = stoi(log.substr(c2 + 1));
            if (isStart) {
                if (!st.empty()) total[st.top()] += t - prev;
                st.push(id);
                prev = t;
            } else {
                total[st.top()] += t - prev + 1;
                st.pop();
                prev = t + 1;
            }
        }
        return total;
    }
};
