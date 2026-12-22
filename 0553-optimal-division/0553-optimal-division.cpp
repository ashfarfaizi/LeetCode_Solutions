#include <bits/stdc++.h>
using namespace std;

class Solution {
    struct Node {
        double maxVal = -1.0;
        double minVal = 1e18;
        string maxExpr;
        string minExpr;
    };

public:
    string optimalDivision(vector<int>& nums) {
        int n = nums.size();
        vector<vector<Node>> dp(n, vector<Node>(n));

        for (int i = 0; i < n; ++i) {
            string valStr = to_string(nums[i]);
            dp[i][i] = {static_cast<double>(nums[i]), static_cast<double>(nums[i]), valStr, valStr};
        }

        for (int len = 2; len <= n; ++len) {
            for (int i = 0; i + len - 1 < n; ++i) {
                int j = i + len - 1;
                for (int k = i; k < j; ++k) {
                    const Node& left = dp[i][k];
                    const Node& right = dp[k + 1][j];

                    double candMax = left.maxVal / right.minVal;
                    if (candMax > dp[i][j].maxVal) {
                        dp[i][j].maxVal = candMax;
                        string rightPart = (k + 1 < j) ? "(" + right.minExpr + ")" : right.minExpr;
                        dp[i][j].maxExpr = left.maxExpr + "/" + rightPart;
                    }

                    double candMin = left.minVal / right.maxVal;
                    if (candMin < dp[i][j].minVal) {
                        dp[i][j].minVal = candMin;
                        string rightPart = (k + 1 < j) ? "(" + right.maxExpr + ")" : right.maxExpr;
                        dp[i][j].minExpr = left.minExpr + "/" + rightPart;
                    }
                }
            }
        }

        return dp[0][n - 1].maxExpr;
    }
};
