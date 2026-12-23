#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    int nextGreaterElement(int n) {
        int digitCount[10] = {0};
        long long prefix = n;
        int prevDigit = -1;
        int pivotDigit = -1;

        while (prefix > 0) {
            int currDigit = prefix % 10;
            prefix /= 10;

            if (currDigit < prevDigit) {
                pivotDigit = currDigit;
                ++digitCount[pivotDigit];
                break;
            }

            ++digitCount[currDigit];
            prevDigit = currDigit;
        }

        if (pivotDigit == -1) {
            return -1;
        }

        for (int candidate = pivotDigit + 1; candidate <= 9; ++candidate) {
            if (digitCount[candidate] > 0) {
                prefix = prefix * 10 + candidate;
                --digitCount[candidate];
                break;
            }
        }

        for (int d = 0; d <= 9; ++d) {
            while (digitCount[d] > 0) {
                prefix = prefix * 10 + d;
                --digitCount[d];
            }
        }

        return (prefix > INT_MAX) ? -1 : static_cast<int>(prefix);
    }
};
