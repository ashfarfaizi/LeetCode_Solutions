/*
 * Approach: Longest non-decreasing subsequence ending at each index, using
 * patience sorting. tails[len - 1] is the smallest possible last height of a
 * course of length len. For each obstacle, upper_bound finds the first tail
 * strictly greater (equal heights may repeat); its position + 1 is the
 * answer, and the obstacle replaces that tail (or extends the array).
 *
 * Time:  O(n log n)
 * Space: O(n)
 */
class Solution {
public:
    vector<int> longestObstacleCourseAtEachPosition(vector<int>& obstacles) {
        vector<int> tails, ans;
        ans.reserve(obstacles.size());
        for (int h : obstacles) {
            auto it = upper_bound(tails.begin(), tails.end(), h);
            ans.push_back(int(it - tails.begin()) + 1);
            if (it == tails.end()) tails.push_back(h);
            else *it = h;
        }
        return ans;
    }
};
