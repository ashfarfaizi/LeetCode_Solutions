/*
 * Approach: Sort the paths lexicographically so a parent comes right before
 * its descendants. Keep a path unless it starts with the last kept path
 * followed by '/'.
 * Time: O(n * L log n)  Space: O(n * L) for the output
 */
class Solution {
public:
    vector<string> removeSubfolders(vector<string>& folder) {
        sort(folder.begin(), folder.end());
        vector<string> result;
        for (const string& f : folder) {
            if (!result.empty()) {
                const string& last = result.back();
                if (f.size() > last.size() && f.compare(0, last.size(), last) == 0 &&
                    f[last.size()] == '/')
                    continue;
            }
            result.push_back(f);
        }
        return result;
    }
};
