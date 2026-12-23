/*
 * Approach: Split each log at its first space into identifier and content.
 * Letter-logs (content starts with a letter) are sorted by content, then by
 * identifier; digit-logs keep their original relative order. A stable
 * partition moves letter-logs to the front, then only that prefix is sorted.
 *
 * Time:  O(n log n * L) - sorting with string comparisons of length L.
 * Space: O(n)          - storage used by the stable partition.
 */
class Solution {
public:
    vector<string> reorderLogFiles(vector<string>& logs) {
        auto isLetterLog = [](const string& log) {
            return isalpha(static_cast<unsigned char>(log[log.find(' ') + 1]));
        };
        auto mid = stable_partition(logs.begin(), logs.end(), isLetterLog);
        sort(logs.begin(), mid, [](const string& a, const string& b) {
            size_t sa = a.find(' '), sb = b.find(' ');
            int cmp = a.compare(sa + 1, string::npos, b, sb + 1, string::npos);
            if (cmp != 0) return cmp < 0;
            return a.compare(0, sa, b, 0, sb) < 0;
        });
        return logs;
    }
};
