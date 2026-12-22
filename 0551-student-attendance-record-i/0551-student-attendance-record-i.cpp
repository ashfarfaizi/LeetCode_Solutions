#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    bool checkRecord(string s) {
        int totalAbsences = 0;
        int consecutiveLates = 0;

        for (char record : s) {
            if (record == 'A') {
                ++totalAbsences;
                consecutiveLates = 0;
                if (totalAbsences >= 2) {
                    return false;
                }
            } else if (record == 'L') {
                ++consecutiveLates;
                if (consecutiveLates >= 3) {
                    return false;
                }
            } else {
                consecutiveLates = 0;
            }
        }

        return true;
    }
};
