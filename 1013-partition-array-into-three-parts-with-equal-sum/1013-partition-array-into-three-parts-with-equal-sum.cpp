/*
 * Approach: The total must be divisible by 3. Scan with a running sum and
 * count how many times it hits total/3 (resetting after each hit). If we can
 * cut at least two parts before the last element, the remaining suffix must
 * also sum to total/3. Stopping at n-1 guarantees the third part is non-empty
 * (this matters when total == 0).
 *
 * Time:  O(n)
 * Space: O(1)
 */
class Solution {
public:
    bool canThreePartsEqualSum(vector<int>& arr) {
        int total = accumulate(arr.begin(), arr.end(), 0);
        if (total % 3 != 0) return false;
        int part = total / 3;

        int running = 0, cuts = 0;
        for (size_t i = 0; i + 1 < arr.size(); ++i) {
            running += arr[i];
            if (running == part) {
                ++cuts;
                running = 0;
                if (cuts == 2) return true;
            }
        }
        return false;
    }
};
