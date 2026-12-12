/*
 * Approach: Treat each soldier as the middle of a team. Count how many
 * soldiers to its left are smaller/larger and how many to its right are
 * smaller/larger. Increasing teams through j number leftSmaller * rightLarger,
 * decreasing ones leftLarger * rightSmaller.
 *
 * Time:  O(n^2)
 * Space: O(1)
 */
class Solution {
public:
    int numTeams(vector<int>& rating) {
        int n = rating.size(), teams = 0;
        for (int j = 1; j < n - 1; ++j) {
            int leftSmaller = 0, leftLarger = 0, rightSmaller = 0, rightLarger = 0;
            for (int i = 0; i < j; ++i)
                rating[i] < rating[j] ? ++leftSmaller : ++leftLarger;
            for (int k = j + 1; k < n; ++k)
                rating[k] < rating[j] ? ++rightSmaller : ++rightLarger;
            teams += leftSmaller * rightLarger + leftLarger * rightSmaller;
        }
        return teams;
    }
};
