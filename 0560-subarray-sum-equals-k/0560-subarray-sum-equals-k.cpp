#include <bits/stdc++.h>
using namespace std;

class Solution {
    struct FenwickTree {
        int n;
        vector<int> tree;

        FenwickTree(int size) : n(size), tree(size + 1, 0) {}

        void add(int idx, int delta) {
            for (; idx <= n; idx += idx & -idx) {
                tree[idx] += delta;
            }
        }

        int prefixQuery(int idx) const {
            int sum = 0;
            for (; idx > 0; idx -= idx & -idx) {
                sum += tree[idx];
            }
            return sum;
        }

        int pointCount(int idx) const {
            return prefixQuery(idx) - prefixQuery(idx - 1);
        }
    };

public:
    int subarraySum(vector<int>& nums, int k) {
        int n = static_cast<int>(nums.size());
        vector<long long> pref(n + 1, 0);
        for (int i = 0; i < n; ++i) {
            pref[i + 1] = pref[i] + nums[i];
        }

        vector<long long> coords = pref;
        sort(coords.begin(), coords.end());
        coords.erase(unique(coords.begin(), coords.end()), coords.end());

        auto getRank = [&](long long val) -> int {
            auto it = lower_bound(coords.begin(), coords.end(), val);
            if (it == coords.end() || *it != val) {
                return -1;
            }
            return static_cast<int>(it - coords.begin()) + 1;
        };

        FenwickTree bit(static_cast<int>(coords.size()));
        bit.add(getRank(0), 1);

        int totalSubarrays = 0;
        for (int r = 1; r <= n; ++r) {
            long long neededPrefix = pref[r] - k;
            int targetRank = getRank(neededPrefix);
            if (targetRank != -1) {
                totalSubarrays += bit.pointCount(targetRank);
            }
            bit.add(getRank(pref[r]), 1);
        }

        return totalSubarrays;
    }
};
