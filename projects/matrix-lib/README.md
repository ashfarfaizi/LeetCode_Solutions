# matrix-lib

A small header-only C++17 dense matrix library (`double` elements, row-major
storage). Meant for small linear-algebra jobs and as a readable reference
implementation rather than a BLAS replacement.

```cpp
#include "matrix.hpp"

mat::Matrix a{{1, 2}, {3, 4}};
mat::Matrix b(2, 2, 1.0);        // 2x2 filled with 1.0
auto c = a + b * 3.0;            // element-wise ops and scalar scaling
double x = c(1, 0);              // unchecked access
double y = c.at(1, 0);           // bounds-checked, throws std::out_of_range
c.approxEqual(a, 1e-9);          // tolerance comparison for float results
```

Matrix product and transpose:

```cpp
mat::Matrix p = a * b;           // requires a.cols() == b.rows()
p *= a;                          // in-place product
mat::Matrix t = p.transpose();

auto id = mat::Matrix::identity(3);
mat::Matrix::diag({1, 2, 3});     // 3x3 with 1, 2, 3 on the diagonal
a.diagonal();                    // [1; 4]: main diagonal as a column, any shape
mat::Matrix fib{{1, 1}, {1, 0}};
fib.pow(10)(0, 1);               // 55: fast exponentiation by squaring
mat::Matrix{{0, 1}, {0, 0}}.exp(); // [[1, 1], [0, 1]]: matrix exponential e^A (scaling and squaring)
a.trace();                       // sum of the diagonal (square only)
a.determinant();                 // -2, Gaussian elimination with partial pivoting
a.rank();                        // 2; works for any shape, tolerance-based
a.rref();                        // reduced row echelon form; rref(eps, &pivots) also reports pivot columns
a.nullSpace();                   // columns span {x : A x = 0}; cols() - rank() of them
a.columnSpace();                 // A's pivot columns: a basis of the range, rank() of them
a.frobeniusNorm();               // sqrt(30); also norm1() (max col sum) and normInf() (max row sum)
a.inverse();                     // Gauss-Jordan; throws std::domain_error if singular
a.minor(0, 1);                   // 3: det of a with row 0 and column 1 removed
a.cofactorMatrix();              // [[4, -3], [-2, 1]]
a.adjugate();                    // [[4, -2], [-3, 1]]; a * adj(a) == det(a) * I, even if singular
a.conditionNumber1();            // ||A||_1 * ||A^-1||_1 = 21; large means ill-conditioned

// Solve A x = b (b may have several columns). Prefer this over inverse() * b.
mat::Matrix A{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}};
mat::Matrix rhs{{8}, {-11}, {-3}};
std::cout << A.solve(rhs);       // [2]\n[3]\n[-1]\n
```

Slicing (all return copies):

```cpp
mat::Matrix m{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
m.row(1);                        // [4, 5, 6]
m.col(2);                        // 3x1 column [3; 6; 9]
m.submatrix(1, 1, 2, 2);         // [[5, 6], [8, 9]]; throws std::out_of_range if it doesn't fit
m.removeRow(0); m.removeCol(1);  // copies with that row / column deleted
m.sum();                         // 45; m.mean() is 5
m.min();                         // 1; m.max() is 9, m.maxAbs() the largest |element|
m.argMax();                      // {2, 2}: (row, col) of the max; argMin() likewise
m.rowSums();                     // 3x1 [6; 15; 24]
m.colSums();                     // 1x3 [12, 15, 18]
m.rowMeans();                    // 3x1 [2; 5; 8]; m.colMeans() is 1x3 [4, 5, 6]
m.cumSumRows();                  // running totals along rows: [[1, 3, 6], [4, 9, 15], ...]; cumSumCols() down columns
m.normalizeRows();               // each row scaled to unit length (zero rows kept); normalizeCols() for columns
m.reshape(1, 9);                 // [1, 2, ..., 9]: same row-major order, new shape
m.flipRows(); m.flipCols();      // reverse row order / column order
m.rot90();                       // rotate counter-clockwise; rot90(-1) clockwise, rot90(2) half turn
m.roll(1, -1);                   // circular shift: down 1 row, left 1 column, wrapping around
```

In-place row and column swaps (both throw `std::out_of_range` on a bad index):

```cpp
m.swapRows(0, 2);                // first and last rows exchanged
m.swapCols(0, 1);                // first two columns exchanged
```

Joining matrices:

```cpp
mat::Matrix::hstack(a, b);       // [a | b], needs equal row counts
mat::Matrix::vstack(a, b);       // a on top of b, needs equal column counts
mat::Matrix::repmat(a, 2, 3);    // tile a as a 2x3 grid of copies
```

Other products:

```cpp
a.hadamard(b);                   // element-wise product; shapes must match
a.map([](double x) { return x * x; });  // apply a function to every element
mat::Matrix::kronecker(a, b);    // block matrix [a(i,j) * b]; (ra*rb) x (ca*cb)

mat::Matrix u{{1}, {2}, {3}}, w{{4, 5}};
mat::Matrix::outer(u, w);        // 3x2 [[4, 5], [8, 10], [12, 15]]; rows or columns accepted
mat::Matrix::dot(u, u);          // 14; vectors must have equal length
u.isVector();                    // true for 1 x n or n x 1
```

LU factorisation, for solving many systems with the same coefficient matrix:

```cpp
mat::LU f = A.lu();              // P A = L U with partial pivoting; throws if singular
f.solve(rhs);                    // O(n^2) per right-hand side once factored
f.determinant();                 // product of U's diagonal times the permutation sign
f.permutation() * A;             // equals f.L * f.U
```

Cholesky factorisation for symmetric positive-definite matrices:

```cpp
mat::Matrix S{{4, 12, -16}, {12, 37, -43}, {-16, -43, 98}};
S.isSymmetric();                 // true (tolerance-based)
A.symmetricPart() + A.skewPart(); // == A; parts satisfy isSymmetric()/isSkewSymmetric()
S.isPositiveDefinite();          // true; {{1, 2}, {2, 1}} is not (an eigenvalue is -1)
mat::Matrix L = S.cholesky();    // lower-triangular, S == L * L.transpose()
                                 // throws std::domain_error if not positive definite
```

Structural checks, all tolerance-based (the triangular ones also accept
rectangular, trapezoidal shapes):

```cpp
L.isLowerTriangular();           // true
mat::Matrix::identity(3).isDiagonal();  // true
A.qr().Q.isOrthogonal();         // Q^T Q == I
mat::Matrix{{0.5, 0.5}, {0.5, 0.5}}.isIdempotent();  // true: P * P == P (a projection)
mat::Matrix{{0, 1}, {1, 0}}.isInvolutory();          // true: A * A == I (its own inverse)
```

Triangular parts, as numpy's `triu` / `tril` (`k` shifts the diagonal:
positive above, negative below):

```cpp
mat::Matrix M{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
M.upperTriangle();               // [1 2 3; 0 5 6; 0 0 9]
M.lowerTriangle(-1);             // strictly lower: [0 0 0; 4 0 0; 7 8 0]
M.lowerTriangle(-1) + M.upperTriangle();  // == M
```

Householder QR for any matrix with at least as many rows as columns:

```cpp
mat::QR q = A.qr();              // A == q.Q * q.R; q.Q is orthogonal, q.R upper-triangular

// Least squares: fit y = c0 + c1 x to (0,1), (1,2), (2,2), (3,4)
mat::Matrix X{{1, 0}, {1, 1}, {1, 2}, {1, 3}};
mat::Matrix y{{1}, {2}, {2}, {4}};
X.leastSquares(y);               // [0.9; 0.9]; throws std::domain_error if X is rank-deficient
X.pseudoInverse() * y;           // same answer; pinv is a left inverse (tall) or right inverse (wide)
```

Dominant eigenvalue by power iteration:

```cpp
mat::Eigenpair e = mat::Matrix{{2, 1}, {1, 2}}.dominantEigen();
e.value;                         // 3
e.vector;                        // unit vector ~ [0.707; 0.707]
// throws std::runtime_error if it does not converge (e.g. complex eigenvalues)
```

Shape mismatches throw `std::invalid_argument`.

## Build and test

```sh
make test        # builds build/tests with -Wall -Wextra and runs it
make clean
```

Or without make:

```sh
g++ -std=c++17 -Wall -Wextra -Iinclude tests/tests.cpp -o tests_bin && ./tests_bin
```
