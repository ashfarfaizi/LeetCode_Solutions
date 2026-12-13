/*
 * Approach: Compress the string into runs of equal characters and count each
 * letter overall. A single run can grow by one if another copy of its letter
 * exists elsewhere: min(len + 1, total[c]). Two runs of the same letter
 * separated by exactly one other character can be joined by swapping that
 * gap: min(left + right + 1, total[c]) - the cap handles the case where no
 * spare copy exists outside the two runs.
 *
 * Time:  O(n)
 * Space: O(n) for the runs
 */
class Solution {
public:
    int maxRepOpt1(string text) {
        array<int, 26> total{};
        for (char ch : text) ++total[ch - 'a'];

        vector<pair<char, int>> runs;
        for (char ch : text) {
            if (!runs.empty() && runs.back().first == ch) ++runs.back().second;
            else runs.emplace_back(ch, 1);
        }

        int best = 0;
        for (const auto& [ch, len] : runs)
            best = max(best, min(len + 1, total[ch - 'a']));

        for (size_t i = 1; i + 1 < runs.size(); ++i) {
            if (runs[i].second == 1 && runs[i - 1].first == runs[i + 1].first) {
                char ch = runs[i - 1].first;
                int joined = runs[i - 1].second + runs[i + 1].second + 1;
                best = max(best, min(joined, total[ch - 'a']));
            }
        }
        return best;
    }
};
