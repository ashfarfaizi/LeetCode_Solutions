// Minimal self-contained test runner for matrix-lib.
#include "matrix.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED: " #cond "\n"; \
        }                                                                    \
    } while (0)

#define CHECK_THROWS(expr, Ex)                                               \
    do {                                                                     \
        bool thrown = false;                                                 \
        try { (void)(expr); } catch (const Ex&) { thrown = true; }           \
        CHECK(thrown && #expr " throws " #Ex);                               \
    } while (0)

using mat::Matrix;

static void testConstruction() {
    Matrix z(2, 3);
    CHECK(z.rows() == 2 && z.cols() == 3);
    CHECK(z(1, 2) == 0.0);
    CHECK(!z.isSquare());

    Matrix m{{1, 2}, {3, 4}};
    CHECK(m.isSquare());
    CHECK(m(0, 1) == 2 && m(1, 0) == 3);
    CHECK(m.at(1, 1) == 4);
    CHECK_THROWS(m.at(2, 0), std::out_of_range);
    CHECK_THROWS((Matrix{{1, 2}, {3}}), std::invalid_argument);
}

static void testArithmetic() {
    Matrix a{{1, 2}, {3, 4}};
    Matrix b{{5, 6}, {7, 8}};
    CHECK((a + b == Matrix{{6, 8}, {10, 12}}));
    CHECK((b - a == Matrix{{4, 4}, {4, 4}}));
    CHECK((a * 2.0 == Matrix{{2, 4}, {6, 8}}));
    CHECK((0.5 * a == Matrix{{0.5, 1}, {1.5, 2}}));
    CHECK((-a == Matrix{{-1, -2}, {-3, -4}}));
    CHECK_THROWS(a + Matrix(2, 3), std::invalid_argument);
}

static void testApproxEqual() {
    Matrix a{{0.1 + 0.2}};
    Matrix b{{0.3}};
    CHECK(a != b);
    CHECK(a.approxEqual(b));
    CHECK(!a.approxEqual(Matrix(1, 2)));
}

static void testProductAndTranspose() {
    Matrix a{{1, 2, 3}, {4, 5, 6}};
    Matrix b{{7, 8}, {9, 10}, {11, 12}};
    CHECK((a * b == Matrix{{58, 64}, {139, 154}}));
    CHECK((b * a == Matrix{{39, 54, 69}, {49, 68, 87}, {59, 82, 105}}));
    CHECK_THROWS(a * a, std::invalid_argument);

    CHECK((a.transpose() == Matrix{{1, 4}, {2, 5}, {3, 6}}));
    CHECK(a.transpose().transpose() == a);
    // (AB)^T == B^T A^T
    CHECK((a * b).transpose() == b.transpose() * a.transpose());

    Matrix c{{1, 1}, {0, 1}};
    c *= Matrix{{1, 0}, {1, 1}};
    CHECK((c == Matrix{{2, 1}, {1, 1}}));
}

static void testIdentityPowTrace() {
    Matrix i3 = Matrix::identity(3);
    CHECK(i3.trace() == 3.0);
    Matrix a{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    CHECK(a * i3 == a && i3 * a == a);
    CHECK(a.trace() == 15.0);

    // Fibonacci via [[1,1],[1,0]]^n = [[F(n+1),F(n)],[F(n),F(n-1)]]
    Matrix fib{{1, 1}, {1, 0}};
    CHECK(fib.pow(0) == Matrix::identity(2));
    CHECK(fib.pow(1) == fib);
    CHECK(fib.pow(10)(0, 1) == 55.0);
    CHECK(fib.pow(30)(0, 1) == 832040.0);
    CHECK(a.pow(3) == a * a * a);

    CHECK_THROWS(Matrix(2, 3).pow(2), std::invalid_argument);
    CHECK_THROWS(Matrix(2, 3).trace(), std::invalid_argument);
}

static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

static void testDeterminant() {
    CHECK(near(Matrix{{4}}.determinant(), 4));
    CHECK(near((Matrix{{1, 2}, {3, 4}}).determinant(), -2));
    CHECK(near((Matrix{{6, 1, 1}, {4, -2, 5}, {2, 8, 7}}).determinant(), -306));
    // Needs a row swap: the first pivot is zero.
    CHECK(near((Matrix{{0, 1}, {1, 0}}).determinant(), -1));
    CHECK(near((Matrix{{0, 2, 1}, {1, 0, 0}, {0, 0, 3}}).determinant(), -6));
    // Singular: linearly dependent rows.
    CHECK(near((Matrix{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}).determinant(), 0, 1e-9));
    CHECK(Matrix::identity(5).determinant() == 1.0);
    // det(AB) == det(A) det(B)
    Matrix a{{2, -1, 0}, {1, 3, 4}, {0, 5, -2}};
    Matrix b{{1, 0, 2}, {-1, 1, 0}, {3, 2, 1}};
    CHECK(near((a * b).determinant(), a.determinant() * b.determinant(), 1e-7));
    CHECK_THROWS(Matrix(2, 3).determinant(), std::invalid_argument);

    Matrix s{{1, 2}, {3, 4}, {5, 6}};
    s.swapRows(0, 2);
    CHECK((s == Matrix{{5, 6}, {3, 4}, {1, 2}}));
    CHECK_THROWS(s.swapRows(0, 3), std::out_of_range);

    Matrix t{{1, 2, 3}, {4, 5, 6}};
    t.swapCols(0, 2);
    CHECK((t == Matrix{{3, 2, 1}, {6, 5, 4}}));
    t.swapCols(1, 1);
    CHECK((t == Matrix{{3, 2, 1}, {6, 5, 4}}));
    CHECK_THROWS(t.swapCols(0, 3), std::out_of_range);
    // Swapping two columns flips the sign of the determinant, like rows.
    Matrix d{{2, -1, 0}, {1, 3, 4}, {0, 5, -2}};
    Matrix dc = d;
    dc.swapCols(0, 1);
    CHECK(near(dc.determinant(), -d.determinant(), 1e-9));
}

static void testInverse() {
    Matrix a{{4, 7}, {2, 6}};
    CHECK(a.inverse().approxEqual(Matrix{{0.6, -0.7}, {-0.2, 0.4}}));
    CHECK((a * a.inverse()).approxEqual(Matrix::identity(2)));

    // Zero leading pivot forces a row swap.
    Matrix b{{0, 2, 1}, {1, 0, 0}, {0, 0, 3}};
    CHECK((b * b.inverse()).approxEqual(Matrix::identity(3)));
    CHECK((b.inverse() * b).approxEqual(Matrix::identity(3)));

    Matrix c{{2, -1, 0}, {-1, 2, -1}, {0, -1, 2}};
    CHECK(c.inverse().approxEqual(Matrix{{0.75, 0.5, 0.25}, {0.5, 1, 0.5}, {0.25, 0.5, 0.75}}));
    CHECK(c.inverse().inverse().approxEqual(c));
    CHECK(near(c.inverse().determinant(), 1.0 / c.determinant()));

    CHECK_THROWS((Matrix{{1, 2}, {2, 4}}).inverse(), std::domain_error);
    CHECK_THROWS(Matrix(2, 3).inverse(), std::invalid_argument);
}

static void testSolveAndPrint() {
    // 2x + y - z = 8, -3x - y + 2z = -11, -2x + y + 2z = -3  ->  (2, 3, -1)
    Matrix a{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}};
    Matrix b{{8}, {-11}, {-3}};
    CHECK(a.solve(b).approxEqual(Matrix{{2}, {3}, {-1}}));

    // Several right-hand sides at once: solving against I gives the inverse.
    CHECK(a.solve(Matrix::identity(3)).approxEqual(a.inverse()));

    Matrix swapNeeded{{0, 1}, {1, 1}};
    CHECK(swapNeeded.solve(Matrix{{2}, {5}}).approxEqual(Matrix{{3}, {2}}));

    CHECK_THROWS((Matrix{{1, 2}, {2, 4}}).solve(Matrix{{1}, {2}}), std::domain_error);
    CHECK_THROWS(a.solve(Matrix(2, 1)), std::invalid_argument);

    std::ostringstream os;
    os << Matrix{{1, 2.5}, {-3, 0}};
    CHECK(os.str() == "[1, 2.5]\n[-3, 0]\n");
}

static void testReshape() {
    Matrix m{{1, 2, 3}, {4, 5, 6}};
    CHECK(m.reshape(3, 2) == (Matrix{{1, 2}, {3, 4}, {5, 6}}));
    CHECK(m.reshape(1, 6) == (Matrix{{1, 2, 3, 4, 5, 6}}));
    CHECK(m.reshape(6, 1).transpose() == m.reshape(1, 6));
    CHECK(m.reshape(3, 2).reshape(2, 3) == m);
    CHECK_THROWS(m.reshape(4, 2), std::invalid_argument);
    CHECK(Matrix().reshape(0, 5).rows() == 0);
}

static void testFlipAndRotate() {
    Matrix m{{1, 2, 3}, {4, 5, 6}};
    CHECK(m.flipRows() == (Matrix{{4, 5, 6}, {1, 2, 3}}));
    CHECK(m.flipCols() == (Matrix{{3, 2, 1}, {6, 5, 4}}));
    CHECK(m.rot90() == (Matrix{{3, 6}, {2, 5}, {1, 4}}));
    CHECK(m.rot90(-1) == (Matrix{{4, 1}, {5, 2}, {6, 3}}));
    CHECK(m.rot90(3) == m.rot90(-1));
    CHECK(m.rot90(2) == (Matrix{{6, 5, 4}, {3, 2, 1}}));
    CHECK(m.rot90(4) == m && m.rot90(0) == m);
    CHECK(m.rot90().rot90().rot90().rot90() == m);
    CHECK(m.flipRows().flipRows() == m);
    Matrix sq{{1, 2}, {3, 4}};
    CHECK(std::fabs(sq.rot90(2).determinant() - sq.determinant()) < 1e-12);
    CHECK(Matrix().rot90().rows() == 0);
}

static void testCofactorsAndAdjugate() {
    Matrix a{{1, 2, 3}, {0, 4, 5}, {1, 0, 6}};
    CHECK(std::fabs(a.minor(0, 0) - 24) < 1e-9);
    CHECK(std::fabs(a.minor(1, 2) - (-2)) < 1e-9);
    CHECK(a.cofactorMatrix().approxEqual(Matrix{{24, 5, -4}, {-12, 3, 2}, {-2, -5, 4}}));
    Matrix adj = a.adjugate();
    CHECK(adj.approxEqual(Matrix{{24, -12, -2}, {5, 3, -5}, {-4, 2, 4}}));
    CHECK((a * adj).approxEqual(Matrix::identity(3) * a.determinant()));
    CHECK(adj.approxEqual(a.inverse() * a.determinant()));

    // Defined for singular matrices, where inverse() throws.
    Matrix s{{1, 2}, {2, 4}};
    CHECK(s.adjugate() == (Matrix{{4, -2}, {-2, 1}}));
    CHECK((s * s.adjugate()).approxEqual(Matrix(2, 2)));
    CHECK((Matrix{{7}}).adjugate() == (Matrix{{1}}));
    CHECK_THROWS(Matrix(2, 3).adjugate(), std::invalid_argument);
    CHECK_THROWS(a.minor(3, 0), std::out_of_range);
}

static void testReductions() {
    Matrix m{{1, 2, 3}, {4, 5, 6}};
    CHECK(m.sum() == 21);
    CHECK(m.rowSums() == (Matrix{{6}, {15}}));
    CHECK(m.colSums() == (Matrix{{5, 7, 9}}));
    CHECK(m.mean() == 3.5);
    CHECK(m.rowSums().sum() == m.colSums().sum());
    // rowSums is A * ones, colSums is ones^T * A.
    CHECK(m.rowSums() == m * Matrix(3, 1, 1.0));
    CHECK(m.colSums() == Matrix(1, 2, 1.0) * m);
    CHECK(Matrix().sum() == 0);
    CHECK_THROWS(Matrix().mean(), std::domain_error);

    CHECK(m.rowMeans().approxEqual(Matrix{{2}, {5}}));
    CHECK(m.colMeans().approxEqual(Matrix{{2.5, 3.5, 4.5}}));
    // The mean of the row means is the overall mean.
    CHECK(std::fabs(m.rowMeans().mean() - m.mean()) < 1e-12);
    CHECK(std::fabs(m.colMeans().mean() - m.mean()) < 1e-12);
    CHECK_THROWS(Matrix(2, 0).rowMeans(), std::domain_error);
    CHECK_THROWS(Matrix(0, 3).colMeans(), std::domain_error);
}

static void testMinMax() {
    Matrix m{{3, -7, 2}, {5, 0, -1}};
    CHECK(m.min() == -7);
    CHECK(m.max() == 5);
    CHECK(m.maxAbs() == 7);
    CHECK((Matrix{{-2, -9}}).max() == -2);
    CHECK((Matrix{{4}}).min() == 4 && (Matrix{{4}}).max() == 4);
    // maxAbs agrees with negation and bounds every entry.
    CHECK((-m).maxAbs() == m.maxAbs());
    CHECK(m.maxAbs() <= m.frobeniusNorm());
    CHECK_THROWS(Matrix().min(), std::domain_error);
    CHECK_THROWS(Matrix().max(), std::domain_error);
    CHECK_THROWS(Matrix().maxAbs(), std::domain_error);
}

static void testArgMinMax() {
    Matrix m{{3, -7, 2}, {5, 0, -1}};
    CHECK(m.argMin() == std::make_pair(std::size_t{0}, std::size_t{1}));
    CHECK(m.argMax() == std::make_pair(std::size_t{1}, std::size_t{0}));
    // The reported position holds min() / max().
    auto [r, c] = m.argMax();
    CHECK(m(r, c) == m.max());
    // Ties resolve to the first occurrence in row-major order.
    Matrix t{{1, 9}, {9, 1}};
    CHECK(t.argMax() == std::make_pair(std::size_t{0}, std::size_t{1}));
    CHECK(t.argMin() == std::make_pair(std::size_t{0}, std::size_t{0}));
    CHECK_THROWS(Matrix().argMin(), std::domain_error);
    CHECK_THROWS(Matrix().argMax(), std::domain_error);
}

static void testCumSum() {
    Matrix m{{1, 2, 3}, {4, 5, 6}};
    CHECK(m.cumSumRows() == (Matrix{{1, 3, 6}, {4, 9, 15}}));
    CHECK(m.cumSumCols() == (Matrix{{1, 2, 3}, {5, 7, 9}}));
    // Last column / row match the plain sums.
    CHECK(m.cumSumRows().col(2) == m.rowSums());
    CHECK(m.cumSumCols().row(1) == m.colSums());
    // Doing both axes gives a 2-D prefix-sum table.
    CHECK(m.cumSumRows().cumSumCols() == (Matrix{{1, 3, 6}, {5, 12, 21}}));
    CHECK(m.cumSumRows().cumSumCols() == m.cumSumCols().cumSumRows());
    CHECK((Matrix{{7}}).cumSumRows() == (Matrix{{7}}));
    CHECK(Matrix().cumSumCols().rows() == 0);
}

static void testNormalize() {
    Matrix m{{3, 4}, {0, 0}, {1, 0}};
    Matrix r = m.normalizeRows();
    CHECK(r.approxEqual(Matrix{{0.6, 0.8}, {0, 0}, {1, 0}}));   // zero row untouched
    // Every non-zero row now has length 1.
    CHECK(std::fabs(r.row(0).frobeniusNorm() - 1.0) < 1e-12);
    Matrix c = (Matrix{{3, 0}, {4, 2}}).normalizeCols();
    CHECK(c.approxEqual(Matrix{{0.6, 0}, {0.8, 1}}));
    CHECK(c.approxEqual((Matrix{{3, 0}, {4, 2}}).transpose().normalizeRows().transpose()));
    // Normalising is idempotent and preserves direction.
    CHECK(r.normalizeRows().approxEqual(r));
    CHECK((Matrix{{-2, 0}}).normalizeRows() == (Matrix{{-1, 0}}));
    CHECK(Matrix().normalizeRows().rows() == 0);
}

static void testOuterAndDot() {
    Matrix col{{1}, {2}, {3}};
    Matrix row{{4, 5}};
    CHECK(col.isVector() && row.isVector());
    CHECK(!(Matrix{{1, 2}, {3, 4}}).isVector());
    CHECK(!Matrix().isVector());
    CHECK(Matrix::outer(col, row) == (Matrix{{4, 5}, {8, 10}, {12, 15}}));
    // Orientation of the inputs doesn't matter.
    CHECK(Matrix::outer(col.transpose(), row.transpose()) == Matrix::outer(col, row));
    // outer(u, v) == u * v^T for column vectors, and has rank 1.
    Matrix v{{4}, {5}};
    CHECK(Matrix::outer(col, v) == col * v.transpose());
    CHECK(Matrix::outer(col, v).rank() == 1);
    CHECK_THROWS(Matrix::outer(Matrix{{1, 2}, {3, 4}}, row), std::invalid_argument);

    CHECK(Matrix::dot(col, Matrix{{4}, {5}, {6}}) == 32);
    CHECK(Matrix::dot(col, Matrix{{4, 5, 6}}) == 32);
    CHECK(Matrix::dot(col, col) == 14);
    CHECK(std::fabs(std::sqrt(Matrix::dot(col, col)) - col.frobeniusNorm()) < 1e-12);
    CHECK(Matrix::dot(Matrix{{1, 0}}, Matrix{{0, 1}}) == 0);  // orthogonal
    CHECK_THROWS(Matrix::dot(col, row), std::invalid_argument);
    CHECK_THROWS(Matrix::dot(Matrix(), Matrix()), std::invalid_argument);
}

static void testDiag() {
    Matrix d = Matrix::diag({2, -1, 5});
    CHECK(d == (Matrix{{2, 0, 0}, {0, -1, 0}, {0, 0, 5}}));
    CHECK(d.isDiagonal());
    CHECK(d.determinant() == -10);
    CHECK(Matrix::diag({1, 1, 1, 1}) == Matrix::identity(4));
    CHECK(Matrix::diag({}) == Matrix());

    Matrix m{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    CHECK(m.diagonal() == (Matrix{{1}, {5}, {9}}));
    CHECK(m.diagonal().sum() == m.trace());
    CHECK((Matrix{{1, 2, 3}, {4, 5, 6}}).diagonal() == (Matrix{{1}, {5}}));   // wide
    CHECK((Matrix{{1, 2}, {3, 4}, {5, 6}}).diagonal() == (Matrix{{1}, {4}})); // tall
    CHECK(Matrix().diagonal().rows() == 0);
    // Round trip: diag(diagonal()) keeps only the diagonal part.
    Matrix dv = m.diagonal();
    CHECK(Matrix::diag({dv(0, 0), dv(1, 0), dv(2, 0)}) == (Matrix{{1, 0, 0}, {0, 5, 0}, {0, 0, 9}}));
}

static void testMap() {
    Matrix m{{1, -2}, {3, -4}};
    CHECK(m.map([](double x) { return x * x; }) == (Matrix{{1, 4}, {9, 16}}));
    CHECK(m.map([](double x) { return std::fabs(x); }) == (Matrix{{1, 2}, {3, 4}}));
    CHECK(m.map([](double x) { return x; }) == m);
    CHECK(m == (Matrix{{1, -2}, {3, -4}}));  // original untouched
    // Integer-returning callables are converted back to double.
    CHECK((Matrix{{1.6, -1.6}}).map([](double x) { return static_cast<int>(x); }) == (Matrix{{1, -1}}));
    Matrix wide(2, 3, 2.0);
    Matrix sq = wide.map([](double x) { return x * 10; });
    CHECK(sq.rows() == 2 && sq.cols() == 3 && sq.sum() == 120);
    CHECK(Matrix().map([](double x) { return x + 1; }) == Matrix());
}

static void testPositiveDefinite() {
    CHECK((Matrix{{4, 12, -16}, {12, 37, -43}, {-16, -43, 98}}).isPositiveDefinite());
    CHECK((Matrix{{2, -1, 0}, {-1, 2, -1}, {0, -1, 2}}).isPositiveDefinite());
    CHECK(Matrix::identity(4).isPositiveDefinite());
    CHECK(!(Matrix{{1, 2}, {2, 1}}).isPositiveDefinite());   // eigenvalues 3 and -1
    CHECK(!(Matrix{{1, 1}, {1, 1}}).isPositiveDefinite());   // only semi-definite
    CHECK(!(Matrix{{2, 1}, {0, 2}}).isPositiveDefinite());   // not symmetric
    CHECK(!Matrix(2, 3).isPositiveDefinite());
    // B^T B is positive definite whenever B has full column rank.
    Matrix b{{1, 2}, {3, 4}, {5, 7}};
    CHECK((b.transpose() * b).isPositiveDefinite());
}

static void testSlicing() {
    Matrix m{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    CHECK(m.row(1) == (Matrix{{4, 5, 6}}));
    CHECK(m.col(2) == (Matrix{{3}, {6}, {9}}));
    CHECK(m.submatrix(1, 1, 2, 2) == (Matrix{{5, 6}, {8, 9}}));
    CHECK(m.submatrix(0, 0, 3, 3) == m);

    Matrix empty = m.submatrix(3, 3, 0, 0);
    CHECK(empty.rows() == 0 && empty.cols() == 0);

    CHECK_THROWS(m.row(3), std::out_of_range);
    CHECK_THROWS(m.col(3), std::out_of_range);
    CHECK_THROWS(m.submatrix(2, 0, 2, 1), std::out_of_range);
    CHECK_THROWS(m.submatrix(0, 1, 1, 3), std::out_of_range);
}

static void testStacking() {
    Matrix a{{1, 2}, {3, 4}};
    Matrix b{{5}, {6}};
    CHECK(Matrix::hstack(a, b) == (Matrix{{1, 2, 5}, {3, 4, 6}}));
    CHECK(Matrix::vstack(a, Matrix{{7, 8}}) == (Matrix{{1, 2}, {3, 4}, {7, 8}}));

    // Round trip with submatrix().
    Matrix aug = Matrix::hstack(a, Matrix::identity(2));
    CHECK(aug.submatrix(0, 2, 2, 2) == Matrix::identity(2));

    CHECK_THROWS(Matrix::hstack(a, Matrix(3, 1)), std::invalid_argument);
    CHECK_THROWS(Matrix::vstack(a, b), std::invalid_argument);
}

static void testRepmat() {
    Matrix a{{1, 2}, {3, 4}};
    CHECK(Matrix::repmat(a, 1, 1) == a);
    CHECK(Matrix::repmat(a, 1, 2) == Matrix::hstack(a, a));
    CHECK(Matrix::repmat(a, 2, 1) == Matrix::vstack(a, a));
    Matrix t = Matrix::repmat(Matrix{{1, 2, 3}}, 2, 2);
    CHECK(t.rows() == 2 && t.cols() == 6);
    CHECK(t == (Matrix{{1, 2, 3, 1, 2, 3}, {1, 2, 3, 1, 2, 3}}));
    // Same as a Kronecker product with a block of ones.
    CHECK(Matrix::repmat(a, 3, 2) == Matrix::kronecker(Matrix(3, 2, 1.0), a));
    Matrix e = Matrix::repmat(a, 0, 3);
    CHECK(e.rows() == 0 && e.cols() == 6);
}

static void testElementwiseAndKronecker() {
    Matrix a{{1, 2}, {3, 4}};
    Matrix b{{0, 5}, {6, 7}};
    CHECK(a.hadamard(b) == (Matrix{{0, 10}, {18, 28}}));
    CHECK(a.hadamard(Matrix(2, 2, 1.0)) == a);
    CHECK_THROWS(a.hadamard(Matrix(2, 3)), std::invalid_argument);

    CHECK(Matrix::kronecker(a, b) == (Matrix{{0, 5, 0, 10},
                                             {6, 7, 12, 14},
                                             {0, 15, 0, 20},
                                             {18, 21, 24, 28}}));
    // I (x) B is block-diagonal; shapes multiply for non-square inputs.
    Matrix k = Matrix::kronecker(Matrix::identity(2), Matrix{{1, 2, 3}});
    CHECK(k.rows() == 2 && k.cols() == 6);
    CHECK(k == (Matrix{{1, 2, 3, 0, 0, 0}, {0, 0, 0, 1, 2, 3}}));
    // Mixed-product property: (A (x) B)(C (x) D) = AC (x) BD.
    Matrix c{{2, 0}, {1, 1}}, d{{1, -1}, {0, 2}};
    CHECK(Matrix::kronecker(a, b) * Matrix::kronecker(c, d) ==
          Matrix::kronecker(a * c, b * d));
    // det(A (x) B) = det(A)^m det(B)^n for n x n A and m x m B.
    CHECK(std::fabs(Matrix::kronecker(a, b).determinant() -
                    std::pow(a.determinant(), 2) * std::pow(b.determinant(), 2)) < 1e-6);
}

static void testRank() {
    CHECK(Matrix::identity(4).rank() == 4);
    CHECK(Matrix(3, 5).rank() == 0);
    CHECK((Matrix{{1, 2}, {2, 4}}).rank() == 1);
    CHECK((Matrix{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}).rank() == 2);
    // Non-square: wide and tall.
    CHECK((Matrix{{1, 0, 2, 1}, {0, 1, 1, 3}}).rank() == 2);
    CHECK((Matrix{{1, 2}, {2, 4}, {3, 6}}).rank() == 1);
    // Leading zero column must be skipped, not treated as a pivot.
    CHECK((Matrix{{0, 1}, {0, 2}}).rank() == 1);
    CHECK(Matrix().rank() == 0);
}

static void testNorms() {
    Matrix m{{1, -2}, {-3, 4}};
    CHECK(std::fabs(m.frobeniusNorm() - std::sqrt(30.0)) < 1e-12);
    CHECK(m.norm1() == 6);    // column sums: 4, 6
    CHECK(m.normInf() == 7);  // row sums: 3, 7
    CHECK(Matrix::identity(3).frobeniusNorm() == std::sqrt(3.0));
    CHECK(Matrix().frobeniusNorm() == 0 && Matrix().norm1() == 0 && Matrix().normInf() == 0);
    // ||A||_1 == ||A^T||_inf
    Matrix w{{1, 2, 3}, {-4, 5, -6}};
    CHECK(w.norm1() == w.transpose().normInf());

    // Condition numbers.
    CHECK(std::fabs(Matrix::identity(4).conditionNumber1() - 1.0) < 1e-12);
    Matrix dg{{2, 0}, {0, 0.5}};
    CHECK(std::fabs(dg.conditionNumber1() - 4.0) < 1e-12);  // 2 * 2
    // inverse of {{1,2},{3,4}} is {{-2,1},{1.5,-0.5}}: norms 6 and 3.5
    Matrix c{{1, 2}, {3, 4}};
    CHECK(std::fabs(c.conditionNumber1() - 21.0) < 1e-9);
    Matrix nearSingular{{1, 1}, {1, 1.0001}};
    CHECK(nearSingular.conditionNumber1() > 1e4);
    CHECK_THROWS(w.conditionNumber1(), std::invalid_argument);
}

static void testLU() {
    Matrix a{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}};
    mat::LU f = a.lu();
    CHECK((f.permutation() * a).approxEqual(f.L * f.U));
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(f.L(i, i) == 1.0);
        for (std::size_t j = i + 1; j < 3; ++j) CHECK(f.L(i, j) == 0.0 && f.U(j, i) == 0.0);
    }
    CHECK(std::fabs(f.determinant() - a.determinant()) < 1e-9);
    CHECK(f.solve(Matrix{{8}, {-11}, {-3}}).approxEqual(Matrix{{2}, {3}, {-1}}));
    CHECK(f.solve(Matrix::identity(3)).approxEqual(a.inverse()));

    // Needs a pivot swap on the first column.
    Matrix s{{0, 1}, {1, 1}};
    mat::LU g = s.lu();
    CHECK(g.sign == -1);
    CHECK((g.permutation() * s).approxEqual(g.L * g.U));
    CHECK(g.solve(Matrix{{2}, {5}}).approxEqual(Matrix{{3}, {2}}));

    CHECK_THROWS((Matrix{{1, 2}, {2, 4}}).lu(), std::domain_error);
    CHECK_THROWS(Matrix(2, 3).lu(), std::invalid_argument);
    CHECK_THROWS(f.solve(Matrix(2, 1)), std::invalid_argument);
}

static void testCholesky() {
    Matrix a{{4, 12, -16}, {12, 37, -43}, {-16, -43, 98}};
    CHECK(a.isSymmetric());
    Matrix l = a.cholesky();
    CHECK(l.approxEqual(Matrix{{2, 0, 0}, {6, 1, 0}, {-8, 5, 3}}));
    CHECK((l * l.transpose()).approxEqual(a));
    CHECK(Matrix::identity(4).cholesky() == Matrix::identity(4));

    CHECK(!(Matrix{{1, 2}, {3, 4}}).isSymmetric());
    CHECK(!Matrix(2, 3).isSymmetric());
    CHECK_THROWS((Matrix{{1, 2}, {3, 4}}).cholesky(), std::invalid_argument);
    // Symmetric but indefinite (eigenvalues 3 and -1).
    CHECK_THROWS((Matrix{{1, 2}, {2, 1}}).cholesky(), std::domain_error);
}

static void testQR() {
    Matrix a{{12, -51, 4}, {6, 167, -68}, {-4, 24, -41}};
    mat::QR f = a.qr();
    CHECK((f.Q * f.R).approxEqual(a));
    CHECK((f.Q.transpose() * f.Q).approxEqual(Matrix::identity(3)));
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < i; ++j) CHECK(f.R(i, j) == 0.0);
    // |R diagonal| matches the textbook result 14, 175, 35.
    CHECK(std::fabs(std::fabs(f.R(0, 0)) - 14) < 1e-9);
    CHECK(std::fabs(std::fabs(f.R(1, 1)) - 175) < 1e-9);
    CHECK(std::fabs(std::fabs(f.R(2, 2)) - 35) < 1e-9);

    // Tall and rank-deficient inputs.
    Matrix tall{{1, 2}, {3, 4}, {5, 6}, {7, 8}};
    mat::QR g = tall.qr();
    CHECK(g.Q.rows() == 4 && g.Q.cols() == 4 && g.R.rows() == 4 && g.R.cols() == 2);
    CHECK((g.Q * g.R).approxEqual(tall));
    CHECK((g.Q * g.Q.transpose()).approxEqual(Matrix::identity(4)));
    Matrix flat{{1, 1}, {1, 1}, {1, 1}};
    CHECK((flat.qr().Q * flat.qr().R).approxEqual(flat));
    CHECK_THROWS(Matrix(2, 3).qr(), std::invalid_argument);
}

static void testLeastSquares() {
    // Fit y = c0 + c1 x through (0,1), (1,3), (2,5), (3,7): exact line 1 + 2x.
    Matrix A{{1, 0}, {1, 1}, {1, 2}, {1, 3}};
    Matrix y{{1}, {3}, {5}, {7}};
    CHECK(A.leastSquares(y).approxEqual(Matrix{{1}, {2}}));

    // Noisy points (0,1), (1,2), (2,2), (3,4): normal equations give 0.9 + 0.9x.
    Matrix noisy{{1}, {2}, {2}, {4}};
    Matrix x = A.leastSquares(noisy);
    CHECK(x.approxEqual(Matrix{{0.9}, {0.9}}));
    // Residual is orthogonal to the column space.
    CHECK((A.transpose() * (A * x - noisy)).approxEqual(Matrix(2, 1)));

    // Square, non-singular: same as solve(). Several right-hand sides at once.
    Matrix s{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}};
    CHECK(s.leastSquares(Matrix::identity(3)).approxEqual(s.inverse()));

    CHECK_THROWS((Matrix{{1, 2}, {2, 4}, {3, 6}}).leastSquares(Matrix(3, 1)), std::domain_error);
    CHECK_THROWS(A.leastSquares(Matrix(3, 1)), std::invalid_argument);
    CHECK_THROWS(Matrix(2, 3).leastSquares(Matrix(2, 1)), std::invalid_argument);
}

static void testPseudoInverse() {
    // Tall, full column rank: left inverse.
    Matrix A{{1, 0}, {1, 1}, {1, 2}, {1, 3}};
    Matrix P = A.pseudoInverse();
    CHECK(P.rows() == 2 && P.cols() == 4);
    CHECK((P * A).approxEqual(Matrix::identity(2)));
    // Matches the normal-equations formula and reproduces leastSquares().
    Matrix At = A.transpose();
    CHECK(P.approxEqual((At * A).inverse() * At));
    Matrix y{{1}, {2}, {2}, {4}};
    CHECK((P * y).approxEqual(A.leastSquares(y)));
    // Penrose conditions A P A = A and P A P = P.
    CHECK((A * P * A).approxEqual(A));
    CHECK((P * A * P).approxEqual(P));

    // Wide, full row rank: right inverse.
    Matrix W{{1, 2, 3}, {0, 1, 4}};
    Matrix Q = W.pseudoInverse();
    CHECK(Q.rows() == 3 && Q.cols() == 2);
    CHECK((W * Q).approxEqual(Matrix::identity(2)));
    CHECK(Q.approxEqual(W.transpose().pseudoInverse().transpose()));

    // Square, non-singular: the ordinary inverse.
    Matrix s{{2, 1, -1}, {-3, -1, 2}, {-2, 1, 2}};
    CHECK(s.pseudoInverse().approxEqual(s.inverse()));

    CHECK_THROWS((Matrix{{1, 2}, {2, 4}, {3, 6}}).pseudoInverse(), std::domain_error);
    CHECK_THROWS((Matrix{{1, 2, 3}, {2, 4, 6}}).pseudoInverse(), std::domain_error);
}

static void testDominantEigen() {
    Matrix a{{2, 1}, {1, 2}};  // eigenvalues 3 and 1
    mat::Eigenpair e = a.dominantEigen();
    CHECK(std::fabs(e.value - 3.0) < 1e-8);
    CHECK(std::fabs(e.vector.frobeniusNorm() - 1.0) < 1e-12);
    CHECK((a * e.vector).approxEqual(e.vector * e.value, 1e-8));
    CHECK(e.iterations > 0);

    // Dominant eigenvalue negative: diag(-5, 2).
    Matrix d{{-5, 0}, {0, 2}};
    mat::Eigenpair f = d.dominantEigen();
    CHECK(std::fabs(f.value + 5.0) < 1e-8);
    CHECK(std::fabs(std::fabs(f.vector(0, 0)) - 1.0) < 1e-8);

    // Non-symmetric 3x3 with eigenvalues 1, 2, 4 (upper-triangular).
    Matrix u{{4, 1, 2}, {0, 2, 3}, {0, 0, 1}};
    CHECK(std::fabs(u.dominantEigen().value - 4.0) < 1e-8);

    CHECK(Matrix(3, 3).dominantEigen().value == 0.0);
    CHECK_THROWS(Matrix(2, 3).dominantEigen(), std::invalid_argument);
    // Rotation by 90 degrees has eigenvalues +-i: no real dominant one.
    CHECK_THROWS((Matrix{{0, -1}, {1, 0}}).dominantEigen(50), std::runtime_error);
}

static void testRref() {
    // Classic textbook example with a free variable.
    mat::Matrix a{{1, 2, -1, -4}, {2, 3, -1, -11}, {-2, 0, -3, 22}};
    std::vector<std::size_t> piv;
    mat::Matrix r = a.rref(1e-10, &piv);
    CHECK(r.approxEqual(mat::Matrix{{1, 0, 0, -8}, {0, 1, 0, 1}, {0, 0, 1, -2}}));
    CHECK((piv == std::vector<std::size_t>{0, 1, 2}));

    // Rank-deficient: second row is twice the first, middle column skipped.
    mat::Matrix b{{1, 2, 3}, {2, 4, 7}, {3, 6, 10}};
    mat::Matrix rb = b.rref(1e-10, &piv);
    CHECK(rb.approxEqual(mat::Matrix{{1, 2, 0}, {0, 0, 1}, {0, 0, 0}}));
    CHECK((piv == std::vector<std::size_t>{0, 2}));
    CHECK(piv.size() == b.rank());
    CHECK(rb(2, 0) == 0.0 && rb(2, 2) == 0.0);  // exact zeros, no -0 noise

    // Wide matrix and the zero matrix.
    mat::Matrix w{{0, 0, 2, 4}};
    CHECK(w.rref().approxEqual(mat::Matrix{{0, 0, 1, 2}}));
    mat::Matrix z(2, 3);
    CHECK(z.rref(1e-10, &piv).approxEqual(z) && piv.empty());

    // Invertible square matrix reduces to the identity.
    mat::Matrix inv{{4, 7}, {2, 6}};
    CHECK(inv.rref().approxEqual(mat::Matrix::identity(2)));
}

static void testNullSpace() {
    // One free variable: x2 = -2 x1 (rref {{1,2,0},{0,0,1},{0,0,0}}).
    Matrix b{{1, 2, 3}, {2, 4, 7}, {3, 6, 10}};
    Matrix nb = b.nullSpace();
    CHECK(nb.rows() == 3 && nb.cols() == 1);
    CHECK(nb.approxEqual(Matrix{{-2}, {1}, {0}}));
    CHECK((b * nb).approxEqual(Matrix(3, 1)));

    // Wide matrix: rank 2, four unknowns -> two basis vectors, each in the kernel.
    Matrix w{{1, 0, 2, -1}, {0, 1, 3, 4}};
    Matrix nw = w.nullSpace();
    CHECK(nw.cols() == 2);
    CHECK((w * nw).approxEqual(Matrix(2, 2)));
    CHECK(nw.cols() + w.rank() == w.cols());  // rank-nullity

    // Invertible matrix has a trivial null space; zero matrix's is everything.
    CHECK(Matrix::identity(3).nullSpace().cols() == 0);
    CHECK(Matrix(2, 3).nullSpace().approxEqual(Matrix::identity(3)));
}

static void testColumnSpace() {
    // Column 1 is twice column 0, so the pivots are columns 0 and 2.
    Matrix b{{1, 2, 3}, {2, 4, 7}, {3, 6, 10}};
    Matrix cb = b.columnSpace();
    CHECK(cb.rows() == 3 && cb.cols() == 2);
    CHECK(cb.approxEqual(Matrix{{1, 3}, {2, 7}, {3, 10}}));
    CHECK(cb.rank() == cb.cols());  // basis vectors are independent

    // Full-rank square matrix: every column is kept.
    Matrix inv{{4, 7}, {2, 6}};
    CHECK(inv.columnSpace().approxEqual(inv));

    // Wide matrix of rank 2 spans R^2; rank + nullity still adds up.
    Matrix w{{1, 0, 2, -1}, {0, 1, 3, 4}};
    CHECK(w.columnSpace().cols() == 2);
    CHECK(w.columnSpace().cols() + w.nullSpace().cols() == w.cols());

    // Zero matrix has an empty column space.
    Matrix z(3, 2);
    CHECK(z.columnSpace().rows() == 3 && z.columnSpace().cols() == 0);
}

static void testTriangleParts() {
    Matrix a{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    CHECK(a.upperTriangle().approxEqual(Matrix{{1, 2, 3}, {0, 5, 6}, {0, 0, 9}}));
    CHECK(a.lowerTriangle().approxEqual(Matrix{{1, 0, 0}, {4, 5, 0}, {7, 8, 9}}));
    CHECK(a.upperTriangle(1).approxEqual(Matrix{{0, 2, 3}, {0, 0, 6}, {0, 0, 0}}));
    CHECK(a.lowerTriangle(-1).approxEqual(Matrix{{0, 0, 0}, {4, 0, 0}, {7, 8, 0}}));
    CHECK(a.upperTriangle(-1).approxEqual(Matrix{{1, 2, 3}, {4, 5, 6}, {0, 8, 9}}));
    CHECK(a.lowerTriangle(5).approxEqual(a) && a.upperTriangle(5).approxEqual(Matrix(3, 3)));
    // The strictly-lower part plus the upper triangle reassemble the matrix.
    CHECK((a.lowerTriangle(-1) + a.upperTriangle()).approxEqual(a));

    // Rectangular shapes give trapezoids.
    Matrix w{{1, 2, 3, 4}, {5, 6, 7, 8}};
    CHECK(w.upperTriangle().approxEqual(Matrix{{1, 2, 3, 4}, {0, 6, 7, 8}}));
    CHECK(w.lowerTriangle(1).approxEqual(Matrix{{1, 2, 0, 0}, {5, 6, 7, 0}}));
    CHECK(w.upperTriangle().isUpperTriangular() && w.lowerTriangle().isLowerTriangular());
    CHECK(Matrix().upperTriangle().rows() == 0);
}

static void testStructuralPredicates() {
    Matrix u{{1, 2, 3}, {0, 4, 5}, {0, 0, 6}};
    CHECK(u.isUpperTriangular() && !u.isLowerTriangular() && !u.isDiagonal());
    CHECK(u.transpose().isLowerTriangular() && !u.transpose().isUpperTriangular());
    CHECK(Matrix::identity(3).isDiagonal());
    CHECK((Matrix{{2, 0}, {0, -3}}).isDiagonal());
    CHECK((Matrix{{1, 1e-14}, {0, 1}}).isDiagonal());          // within tolerance
    CHECK(!(Matrix{{1, 1e-14}, {0, 1}}).isDiagonal(1e-15));
    CHECK(!Matrix(2, 3).isDiagonal());                          // non-square
    CHECK((Matrix{{1, 2}, {0, 3}, {0, 0}}).isUpperTriangular()); // trapezoidal
    CHECK(!(Matrix{{1, 2}, {0, 3}, {0, 1}}).isUpperTriangular());
    CHECK((Matrix{{1, 0, 0}, {2, 3, 0}}).isLowerTriangular());

    const double c = std::cos(0.3), s = std::sin(0.3);
    CHECK((Matrix{{c, -s}, {s, c}}).isOrthogonal());            // rotation
    CHECK((Matrix{{0, 1}, {1, 0}}).isOrthogonal());             // permutation
    CHECK(!(Matrix{{2, 0}, {0, 2}}).isOrthogonal());            // scaled
    CHECK(!Matrix(3, 2).isOrthogonal());

    // Fits the existing factorisations.
    Matrix a{{12, -51, 4}, {6, 167, -68}, {-4, 24, -41}};
    mat::QR f = a.qr();
    CHECK(f.Q.isOrthogonal() && f.R.isUpperTriangular());
    Matrix spd{{4, 12, -16}, {12, 37, -43}, {-16, -43, 98}};
    CHECK(spd.cholesky().isLowerTriangular());
}

static void testSymmetricSkewSplit() {
    Matrix k{{0, 2, -1}, {-2, 0, 4}, {1, -4, 0}};
    CHECK(k.isSkewSymmetric() && !k.isSymmetric());
    CHECK(!(Matrix{{1, 2}, {-2, 0}}).isSkewSymmetric());       // non-zero diagonal
    CHECK(!Matrix(2, 3).isSkewSymmetric());
    CHECK(Matrix(3, 3).isSkewSymmetric() && Matrix(3, 3).isSymmetric());

    Matrix a{{1, 2, 3}, {4, 5, 6}, {7, 8, 10}};
    Matrix s = a.symmetricPart(), w = a.skewPart();
    CHECK(s.isSymmetric() && w.isSkewSymmetric());
    CHECK((s + w).approxEqual(a));
    CHECK(s == (Matrix{{1, 3, 5}, {3, 5, 7}, {5, 7, 10}}));
    CHECK(k.skewPart() == k && k.symmetricPart() == Matrix(3, 3));
    bool threw = false;
    try { (void)Matrix(2, 3).symmetricPart(); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

static void testExp() {
    // exp(0) == I and exp of a diagonal matrix exponentiates the diagonal.
    CHECK(Matrix(3, 3).exp() == Matrix::identity(3));
    Matrix d = Matrix::diag({1.0, -2.0, 0.5});
    CHECK(d.exp().approxEqual(Matrix::diag({std::exp(1.0), std::exp(-2.0), std::exp(0.5)}), 1e-12));
    // Nilpotent: exp([[0,1],[0,0]]) == [[1,1],[0,1]] exactly via the series.
    Matrix n{{0, 1}, {0, 0}};
    CHECK(n.exp().approxEqual(Matrix{{1, 1}, {0, 1}}, 1e-15));
    // Rotation generator: exp(t * [[0,-1],[1,0]]) is rotation by t radians.
    double t = 2.5;
    Matrix rot = Matrix{{0, -t}, {t, 0}}.exp();
    CHECK(rot.approxEqual(Matrix{{std::cos(t), -std::sin(t)}, {std::sin(t), std::cos(t)}}, 1e-12));
    // Large norm forces many squarings; exp(A) * exp(-A) == I when A, -A commute.
    Matrix big{{3, 1, 0}, {0, 3, 1}, {0, 0, 3}};
    Matrix minusBig = big;
    minusBig *= -1.0;
    CHECK((big.exp() * minusBig.exp()).approxEqual(Matrix::identity(3), 1e-9));
    // Jordan block: exp(J) = e^3 * [[1,1,1/2],[0,1,1],[0,0,1]].
    double e3 = std::exp(3.0);
    CHECK(big.exp().approxEqual(Matrix{{e3, e3, e3 / 2}, {0, e3, e3}, {0, 0, e3}}, 1e-9 * e3));
    // det(exp(A)) == exp(trace(A)).
    Matrix g{{0.3, -1.2}, {0.7, 0.1}};
    CHECK(std::fabs(g.exp().determinant() - std::exp(g.trace())) < 1e-12);
    CHECK(Matrix().exp().rows() == 0);
    CHECK_THROWS(Matrix(2, 3).exp(), std::invalid_argument);
}

static void testRemoveRowCol() {
    Matrix m{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    CHECK(m.removeRow(0) == (Matrix{{4, 5, 6}, {7, 8, 9}}));
    CHECK(m.removeRow(2) == (Matrix{{1, 2, 3}, {4, 5, 6}}));
    CHECK(m.removeCol(1) == (Matrix{{1, 3}, {4, 6}, {7, 9}}));
    // Deleting row r and column c gives the submatrix behind minor(r, c).
    CHECK(m.removeRow(1).removeCol(2).determinant() == m.minor(1, 2));
    Matrix one{{5}};
    CHECK(one.removeRow(0).rows() == 0 && one.removeRow(0).cols() == 1);
    CHECK_THROWS(m.removeRow(3), std::out_of_range);
    CHECK_THROWS(m.removeCol(3), std::out_of_range);
    CHECK_THROWS(Matrix().removeRow(0), std::out_of_range);
}

static void testRoll() {
    Matrix m{{1, 2, 3}, {4, 5, 6}};
    CHECK(m.roll(0, 0) == m);
    CHECK(m.roll(0, 1) == (Matrix{{3, 1, 2}, {6, 4, 5}}));
    CHECK(m.roll(0, -1) == (Matrix{{2, 3, 1}, {5, 6, 4}}));
    CHECK(m.roll(1) == (Matrix{{4, 5, 6}, {1, 2, 3}}));
    CHECK(m.roll(1, 1) == (Matrix{{6, 4, 5}, {3, 1, 2}}));
    CHECK(m.roll(2, 3) == m);                        // full periods are no-ops
    CHECK(m.roll(-5, 7) == m.roll(1, 1));            // large shifts wrap
    CHECK(m.roll(3, -2).roll(-3, 2) == m);           // inverse shift undoes it
    Matrix v{{1}, {2}, {3}, {4}};
    CHECK(v.roll(-1) == (Matrix{{2}, {3}, {4}, {1}}));
    CHECK(Matrix(0, 0).roll(3, 3).rows() == 0);
    CHECK(m.roll(1, 2).sum() == m.sum());
}

static void testIdempotentInvolutory() {
    Matrix I = Matrix::identity(3);
    CHECK(I.isIdempotent());
    CHECK(I.isInvolutory());
    CHECK(Matrix(2, 2).isIdempotent());              // zero matrix is a projection
    CHECK(!Matrix(2, 2).isInvolutory());
    Matrix P{{0.5, 0.5}, {0.5, 0.5}};                // projection onto (1,1)/sqrt(2)
    CHECK(P.isIdempotent());
    CHECK(!P.isInvolutory());
    Matrix R{{0, 1}, {1, 0}};                        // swap: its own inverse
    CHECK(R.isInvolutory());
    CHECK(!R.isIdempotent());
    Matrix H{{1, 0}, {0, -1}};                       // reflection across the x-axis
    CHECK(H.isInvolutory());
    CHECK(!(Matrix{{1, 2}, {3, 4}}).isIdempotent());
    CHECK(!(Matrix{{1, 0, 0}, {0, 1, 0}}).isIdempotent());  // non-square
    CHECK(!(Matrix{{1, 0, 0}, {0, 1, 0}}).isInvolutory());
}

int main() {
    testConstruction();
    testArithmetic();
    testApproxEqual();
    testProductAndTranspose();
    testIdentityPowTrace();
    testDeterminant();
    testInverse();
    testSolveAndPrint();
    testSlicing();
    testRemoveRowCol();
    testReshape();
    testFlipAndRotate();
    testCofactorsAndAdjugate();
    testReductions();
    testMinMax();
    testArgMinMax();
    testCumSum();
    testNormalize();
    testOuterAndDot();
    testDiag();
    testMap();
    testPositiveDefinite();
    testStacking();
    testRepmat();
    testElementwiseAndKronecker();
    testRank();
    testNorms();
    testLU();
    testCholesky();
    testQR();
    testLeastSquares();
    testPseudoInverse();
    testDominantEigen();
    testRref();
    testNullSpace();
    testColumnSpace();
    testStructuralPredicates();
    testSymmetricSkewSplit();
    testTriangleParts();
    testExp();
    testRoll();
    testIdempotentInvolutory();
    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
