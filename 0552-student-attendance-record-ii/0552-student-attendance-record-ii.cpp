#include <bits/stdc++.h>
using namespace std;

class Solution {
    static constexpr int MOD = 1e9 + 7;
    static constexpr int STATES = 6;
    using Matrix = array<array<long long, STATES>, STATES>;

    Matrix multiply(const Matrix& A, const Matrix& B) {
        Matrix C{};
        for (int i = 0; i < STATES; ++i) {
            for (int k = 0; k < STATES; ++k) {
                if (A[i][k] == 0) continue;
                for (int j = 0; j < STATES; ++j) {
                    C[i][j] = (C[i][j] + A[i][k] * B[k][j]) % MOD;
                }
            }
        }
        return C;
    }

    Matrix matrixPower(Matrix base, int exp) {
        Matrix res{};
        for (int i = 0; i < STATES; ++i) {
            res[i][i] = 1;
        }
        while (exp > 0) {
            if (exp & 1) {
                res = multiply(res, base);
            }
            base = multiply(base, base);
            exp >>= 1;
        }
        return res;
    }

public:
    int checkRecord(int n) {
        // State encoding: state = absences * 3 + trailing_lates
        Matrix trans{};
        for (int a = 0; a <= 1; ++a) {
            for (int l = 0; l <= 2; ++l) {
                int curr = a * 3 + l;
                // Choose 'P'
                trans[curr][a * 3 + 0] += 1;
                // Choose 'L'
                if (l + 1 <= 2) {
                    trans[curr][a * 3 + (l + 1)] += 1;
                }
                // Choose 'A'
                if (a + 1 <= 1) {
                    trans[curr][(a + 1) * 3 + 0] += 1;
                }
            }
        }

        Matrix finalMat = matrixPower(trans, n);
        long long totalValid = 0;
        for (int state = 0; state < STATES; ++state) {
            totalValid = (totalValid + finalMat[0][state]) % MOD;
        }

        return static_cast<int>(totalValid);
    }
};
