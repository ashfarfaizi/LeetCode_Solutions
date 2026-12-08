/*
 * Approach: maintain the running sum of even values. For each query, remove
 * the old value from the sum if it was even, apply the update, and add the new
 * value back if it is even.
 *
 * Time:  O(n + q)
 * Space: O(1) extra besides the output
 */
class Solution {
public:
    vector<int> sumEvenAfterQueries(vector<int>& nums, vector<vector<int>>& queries) {
        int evenSum = 0;
        for (int x : nums)
            if (x % 2 == 0) evenSum += x;
        vector<int> answer;
        answer.reserve(queries.size());
        for (auto& q : queries) {
            int& x = nums[q[1]];
            if (x % 2 == 0) evenSum -= x;
            x += q[0];
            if (x % 2 == 0) evenSum += x;
            answer.push_back(evenSum);
        }
        return answer;
    }
};
