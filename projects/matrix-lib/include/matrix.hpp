// matrix-lib: a small header-only dense matrix of doubles.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mat {

struct LU;
struct QR;
struct Eigenpair;

class Matrix {
public:
    Matrix() = default;

    Matrix(std::size_t rows, std::size_t cols, double fill = 0.0)
        : rows_(rows), cols_(cols), data_(rows * cols, fill) {}

    // Row-major literal: Matrix{{1, 2}, {3, 4}}. All rows must be the same length.
    Matrix(std::initializer_list<std::initializer_list<double>> init) {
        rows_ = init.size();
        cols_ = rows_ ? init.begin()->size() : 0;
        data_.reserve(rows_ * cols_);
        for (const auto& row : init) {
            if (row.size() != cols_) throw std::invalid_argument("ragged matrix literal");
            data_.insert(data_.end(), row.begin(), row.end());
        }
    }

    static Matrix identity(std::size_t n) {
        Matrix m(n, n);
        for (std::size_t i = 0; i < n; ++i) m(i, i) = 1.0;
        return m;
    }

    // Square matrix with `values` on the main diagonal and zeros elsewhere.
    static Matrix diag(const std::vector<double>& values) {
        Matrix m(values.size(), values.size());
        for (std::size_t i = 0; i < values.size(); ++i) m(i, i) = values[i];
        return m;
    }

    // Places b to the right of a: [a | b]. Row counts must match.
    static Matrix hstack(const Matrix& a, const Matrix& b) {
        if (a.rows_ != b.rows_) throw std::invalid_argument("shape mismatch in hstack");
        Matrix out(a.rows_, a.cols_ + b.cols_);
        for (std::size_t r = 0; r < a.rows_; ++r) {
            for (std::size_t c = 0; c < a.cols_; ++c) out(r, c) = a(r, c);
            for (std::size_t c = 0; c < b.cols_; ++c) out(r, a.cols_ + c) = b(r, c);
        }
        return out;
    }

    // Places b below a. Column counts must match. Row-major storage makes
    // this a plain concatenation of the two data buffers.
    static Matrix vstack(const Matrix& a, const Matrix& b) {
        if (a.cols_ != b.cols_) throw std::invalid_argument("shape mismatch in vstack");
        Matrix out;
        out.rows_ = a.rows_ + b.rows_;
        out.cols_ = a.cols_;
        out.data_.reserve(a.data_.size() + b.data_.size());
        out.data_.insert(out.data_.end(), a.data_.begin(), a.data_.end());
        out.data_.insert(out.data_.end(), b.data_.begin(), b.data_.end());
        return out;
    }

    // Tile a as an r x c grid of copies (MATLAB's repmat), giving an
    // (a.rows*r) x (a.cols*c) matrix. Equal to kronecker(ones(r, c), a);
    // r or c of 0 yields an empty result with the other dimension kept.
    static Matrix repmat(const Matrix& a, std::size_t r, std::size_t c) {
        Matrix out(a.rows_ * r, a.cols_ * c);
        for (std::size_t i = 0; i < out.rows_; ++i)
            for (std::size_t j = 0; j < out.cols_; ++j)
                out(i, j) = a(i % a.rows_, j % a.cols_);
        return out;
    }

    // Kronecker product: every entry a(i, j) is replaced by the block
    // a(i, j) * b, giving an (a.rows*b.rows) x (a.cols*b.cols) matrix.
    static Matrix kronecker(const Matrix& a, const Matrix& b) {
        Matrix out(a.rows_ * b.rows_, a.cols_ * b.cols_);
        for (std::size_t i = 0; i < a.rows_; ++i)
            for (std::size_t j = 0; j < a.cols_; ++j)
                for (std::size_t p = 0; p < b.rows_; ++p)
                    for (std::size_t q = 0; q < b.cols_; ++q)
                        out(i * b.rows_ + p, j * b.cols_ + q) = a(i, j) * b(p, q);
        return out;
    }

    // Outer product of two vectors: (u.size() x v.size()) with entry u_i * v_j.
    // Each argument may be a row or a column vector (one dimension equal to 1).
    static Matrix outer(const Matrix& u, const Matrix& v) {
        if (!u.isVector() || !v.isVector()) throw std::invalid_argument("outer requires two vectors");
        Matrix out(u.data_.size(), v.data_.size());
        for (std::size_t i = 0; i < u.data_.size(); ++i)
            for (std::size_t j = 0; j < v.data_.size(); ++j) out(i, j) = u.data_[i] * v.data_[j];
        return out;
    }

    // Dot product of two vectors with the same number of elements, either of
    // which may be a row or a column.
    static double dot(const Matrix& u, const Matrix& v) {
        if (!u.isVector() || !v.isVector() || u.data_.size() != v.data_.size()) {
            throw std::invalid_argument("dot requires two vectors of equal length");
        }
        double s = 0.0;
        for (std::size_t i = 0; i < u.data_.size(); ++i) s += u.data_[i] * v.data_[i];
        return s;
    }

    // Element-wise (Hadamard) product. Shapes must match.
    Matrix hadamard(const Matrix& o) const {
        requireSameShape(o, "hadamard");
        Matrix out = *this;
        for (std::size_t k = 0; k < data_.size(); ++k) out.data_[k] *= o.data_[k];
        return out;
    }

    // Applies f to every element and returns the result, e.g.
    // m.map([](double x) { return x * x; }). f must be callable as f(double)
    // and return something convertible to double.
    template <class F>
    Matrix map(F f) const {
        Matrix out = *this;
        for (double& x : out.data_) x = static_cast<double>(f(x));
        return out;
    }

    std::size_t rows() const { return rows_; }
    std::size_t cols() const { return cols_; }
    bool isSquare() const { return rows_ == cols_; }
    // True for a 1 x n or n x 1 matrix (including 1 x 1); false when empty.
    bool isVector() const { return !data_.empty() && (rows_ == 1 || cols_ == 1); }

    double& operator()(std::size_t r, std::size_t c) { return data_[r * cols_ + c]; }
    double operator()(std::size_t r, std::size_t c) const { return data_[r * cols_ + c]; }

    // Bounds-checked access.
    double& at(std::size_t r, std::size_t c) {
        check(r, c);
        return (*this)(r, c);
    }
    double at(std::size_t r, std::size_t c) const {
        check(r, c);
        return (*this)(r, c);
    }

    Matrix& operator+=(const Matrix& o) {
        requireSameShape(o, "+");
        for (std::size_t i = 0; i < data_.size(); ++i) data_[i] += o.data_[i];
        return *this;
    }
    Matrix& operator-=(const Matrix& o) {
        requireSameShape(o, "-");
        for (std::size_t i = 0; i < data_.size(); ++i) data_[i] -= o.data_[i];
        return *this;
    }
    Matrix& operator*=(double k) {
        for (double& x : data_) x *= k;
        return *this;
    }

    friend Matrix operator+(Matrix a, const Matrix& b) { return a += b; }
    friend Matrix operator-(Matrix a, const Matrix& b) { return a -= b; }
    friend Matrix operator*(Matrix a, double k) { return a *= k; }
    friend Matrix operator*(double k, Matrix a) { return a *= k; }
    friend Matrix operator-(Matrix a) { return a *= -1.0; }

    // Matrix product. Uses i-k-j loop order so the inner loop walks both
    // operands row-wise, which is cache-friendly for row-major storage.
    friend Matrix operator*(const Matrix& a, const Matrix& b) {
        if (a.cols_ != b.rows_) throw std::invalid_argument("shape mismatch in matrix product");
        Matrix out(a.rows_, b.cols_);
        for (std::size_t i = 0; i < a.rows_; ++i) {
            for (std::size_t k = 0; k < a.cols_; ++k) {
                double aik = a(i, k);
                if (aik == 0.0) continue;
                for (std::size_t j = 0; j < b.cols_; ++j) out(i, j) += aik * b(k, j);
            }
        }
        return out;
    }
    Matrix& operator*=(const Matrix& o) { return *this = *this * o; }

    // Integer power by repeated squaring: O(n^3 log e). pow(0) is the identity.
    Matrix pow(unsigned long long e) const {
        if (!isSquare()) throw std::invalid_argument("pow requires a square matrix");
        Matrix result = identity(rows_);
        Matrix base = *this;
        while (e > 0) {
            if (e & 1ULL) result = result * base;
            e >>= 1;
            if (e > 0) base = base * base;
        }
        return result;
    }

    // Matrix exponential e^A by scaling and squaring: A is scaled by 2^-s so
    // its 1-norm is at most 0.5, e^(A / 2^s) is summed as a Taylor series
    // until the terms stop contributing, and the result is squared s times.
    // Accurate to near double precision for well-conditioned inputs.
    // Requires a square matrix; exp of the empty matrix is empty.
    Matrix exp() const {
        if (!isSquare()) throw std::invalid_argument("exp requires a square matrix");
        int squarings = 0;
        double n1 = norm1();
        while (n1 > 0.5 && squarings < 1024) {
            n1 *= 0.5;
            ++squarings;
        }
        Matrix a = *this;
        a *= std::ldexp(1.0, -squarings);
        Matrix result = identity(rows_);
        Matrix term = identity(rows_);
        for (int k = 1; k <= 30; ++k) {
            term = term * a;
            term *= 1.0 / k;
            result += term;
            if (term.norm1() <= 1e-17 * result.norm1()) break;
        }
        for (int i = 0; i < squarings; ++i) result = result * result;
        return result;
    }

    double trace() const {
        if (!isSquare()) throw std::invalid_argument("trace requires a square matrix");
        double t = 0.0;
        for (std::size_t i = 0; i < rows_; ++i) t += (*this)(i, i);
        return t;
    }

    // Frobenius norm: sqrt of the sum of squared entries.
    double frobeniusNorm() const {
        double s = 0.0;
        for (double x : data_) s += x * x;
        return std::sqrt(s);
    }

    // Induced 1-norm: largest absolute column sum.
    double norm1() const {
        double best = 0.0;
        for (std::size_t c = 0; c < cols_; ++c) {
            double s = 0.0;
            for (std::size_t r = 0; r < rows_; ++r) s += std::fabs((*this)(r, c));
            if (s > best) best = s;
        }
        return best;
    }

    // Induced infinity-norm: largest absolute row sum.
    double normInf() const {
        double best = 0.0;
        for (std::size_t r = 0; r < rows_; ++r) {
            double s = 0.0;
            for (std::size_t c = 0; c < cols_; ++c) s += std::fabs((*this)(r, c));
            if (s > best) best = s;
        }
        return best;
    }

    // 1-norm condition number: ||A||_1 * ||A^-1||_1. Large values (>> 1) mean
    // solving A x = b amplifies input errors; propagates inverse()'s exception
    // for singular matrices. Requires a square matrix.
    double conditionNumber1() const {
        if (!isSquare()) throw std::invalid_argument("conditionNumber1 requires a square matrix");
        if (rows_ == 0) return 0.0;
        return norm1() * inverse().norm1();
    }

    // Determinant by Gaussian elimination with partial pivoting: O(n^3).
    // Each row swap flips the sign; the result is the product of the pivots.
    double determinant() const {
        if (!isSquare()) throw std::invalid_argument("determinant requires a square matrix");
        Matrix m = *this;
        const std::size_t n = rows_;
        double det = 1.0;
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivot = col;
            for (std::size_t r = col + 1; r < n; ++r) {
                if (std::fabs(m(r, col)) > std::fabs(m(pivot, col))) pivot = r;
            }
            if (m(pivot, col) == 0.0) return 0.0;
            if (pivot != col) {
                m.swapRows(pivot, col);
                det = -det;
            }
            det *= m(col, col);
            for (std::size_t r = col + 1; r < n; ++r) {
                double f = m(r, col) / m(col, col);
                if (f == 0.0) continue;
                for (std::size_t c = col; c < n; ++c) m(r, c) -= f * m(col, c);
            }
        }
        return det;
    }

    // Rank via row-echelon reduction with partial pivoting. Works for any
    // shape; entries with magnitude below `eps` are treated as zero.
    std::size_t rank(double eps = 1e-10) const {
        Matrix m = *this;
        std::size_t r = 0;
        for (std::size_t col = 0; col < cols_ && r < rows_; ++col) {
            std::size_t pivot = r;
            for (std::size_t i = r + 1; i < rows_; ++i) {
                if (std::fabs(m(i, col)) > std::fabs(m(pivot, col))) pivot = i;
            }
            if (std::fabs(m(pivot, col)) < eps) continue;
            m.swapRows(pivot, r);
            for (std::size_t i = r + 1; i < rows_; ++i) {
                double f = m(i, col) / m(r, col);
                if (f == 0.0) continue;
                for (std::size_t c = col; c < cols_; ++c) m(i, c) -= f * m(r, c);
            }
            ++r;
        }
        return r;
    }

    // Inverse by Gauss-Jordan elimination on [A | I] with partial pivoting.
    // Throws std::domain_error when a pivot is below `eps` (singular or
    // numerically close to singular).
    Matrix inverse(double eps = 1e-12) const {
        if (!isSquare()) throw std::invalid_argument("inverse requires a square matrix");
        const std::size_t n = rows_;
        Matrix a = *this;
        Matrix inv = identity(n);
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivot = col;
            for (std::size_t r = col + 1; r < n; ++r) {
                if (std::fabs(a(r, col)) > std::fabs(a(pivot, col))) pivot = r;
            }
            if (std::fabs(a(pivot, col)) < eps) throw std::domain_error("matrix is singular");
            a.swapRows(pivot, col);
            inv.swapRows(pivot, col);

            double p = a(col, col);
            for (std::size_t c = 0; c < n; ++c) {
                a(col, c) /= p;
                inv(col, c) /= p;
            }
            for (std::size_t r = 0; r < n; ++r) {
                if (r == col) continue;
                double f = a(r, col);
                if (f == 0.0) continue;
                for (std::size_t c = 0; c < n; ++c) {
                    a(r, c) -= f * a(col, c);
                    inv(r, c) -= f * inv(col, c);
                }
            }
        }
        return inv;
    }

    // LU factorisation with partial pivoting: P A = L U, where L is unit
    // lower-triangular and U upper-triangular. Defined after the class.
    LU lu(double eps = 1e-12) const;

    // Householder QR factorisation A = Q R for rows() >= cols(). Q is an
    // orthogonal rows() x rows() matrix, R is upper-triangular with the
    // shape of A. Works for rank-deficient A too. Defined after the class.
    QR qr() const;

    // Least-squares solution of an overdetermined system: the X minimising
    // ||A X - B|| (column by column), via QR so A^T A is never formed.
    // Requires rows() >= cols() and full column rank, else throws
    // std::invalid_argument / std::domain_error. Defined after the class.
    Matrix leastSquares(const Matrix& b, double eps = 1e-10) const;

    // Moore-Penrose pseudo-inverse for a full-rank matrix. Tall (full column
    // rank): the left inverse (A^T A)^-1 A^T, so pinv(A) * A == I. Wide (full
    // row rank): the right inverse A^T (A A^T)^-1, so A * pinv(A) == I. Both
    // go through leastSquares() (QR), never forming A^T A. Throws
    // std::domain_error if the matrix is rank-deficient.
    Matrix pseudoInverse(double eps = 1e-10) const {
        if (rows_ >= cols_) return leastSquares(identity(rows_), eps);
        return transpose().leastSquares(identity(cols_), eps).transpose();
    }

    // Dominant eigenvalue (largest in magnitude) and a unit eigenvector by
    // power iteration. Converges when that eigenvalue is strictly dominant;
    // throws std::runtime_error if it has not settled after maxIter steps.
    // Defined after the class.
    Eigenpair dominantEigen(std::size_t maxIter = 1000, double tol = 1e-10) const;

    // True if the matrix is square and |a(i,j) - a(j,i)| <= eps everywhere.
    bool isSymmetric(double eps = 1e-12) const {
        if (!isSquare()) return false;
        for (std::size_t i = 0; i < rows_; ++i) {
            for (std::size_t j = i + 1; j < cols_; ++j) {
                if (std::fabs((*this)(i, j) - (*this)(j, i)) > eps) return false;
            }
        }
        return true;
    }

    // True when A^T == -A within eps (square only); the diagonal must be ~0.
    bool isSkewSymmetric(double eps = 1e-12) const {
        if (!isSquare()) return false;
        for (std::size_t i = 0; i < rows_; ++i)
            for (std::size_t j = i; j < cols_; ++j)
                if (std::fabs((*this)(i, j) + (*this)(j, i)) > eps) return false;
        return true;
    }

    // Unique split A = symmetricPart() + skewPart() of a square matrix:
    // (A + A^T) / 2 and (A - A^T) / 2. Throws std::invalid_argument otherwise.
    Matrix symmetricPart() const {
        if (!isSquare()) throw std::invalid_argument("symmetricPart requires a square matrix");
        Matrix out(rows_, cols_);
        for (std::size_t i = 0; i < rows_; ++i)
            for (std::size_t j = 0; j < cols_; ++j)
                out(i, j) = 0.5 * ((*this)(i, j) + (*this)(j, i));
        return out;
    }
    Matrix skewPart() const {
        if (!isSquare()) throw std::invalid_argument("skewPart requires a square matrix");
        Matrix out(rows_, cols_);
        for (std::size_t i = 0; i < rows_; ++i)
            for (std::size_t j = 0; j < cols_; ++j)
                out(i, j) = 0.5 * ((*this)(i, j) - (*this)(j, i));
        return out;
    }

    // Structural predicates. A non-square matrix is never diagonal or
    // orthogonal; the triangular checks accept rectangular (trapezoidal)
    // shapes, e.g. the R factor of a tall QR. All use an absolute tolerance.
    bool isUpperTriangular(double eps = 1e-12) const {
        for (std::size_t i = 1; i < rows_; ++i)
            for (std::size_t j = 0; j < std::min(i, cols_); ++j)
                if (std::fabs((*this)(i, j)) > eps) return false;
        return true;
    }
    bool isLowerTriangular(double eps = 1e-12) const {
        for (std::size_t i = 0; i < rows_; ++i)
            for (std::size_t j = i + 1; j < cols_; ++j)
                if (std::fabs((*this)(i, j)) > eps) return false;
        return true;
    }
    bool isDiagonal(double eps = 1e-12) const {
        return isSquare() && isUpperTriangular(eps) && isLowerTriangular(eps);
    }
    // True if Q^T Q == I within eps, i.e. the columns are orthonormal.
    bool isOrthogonal(double eps = 1e-9) const {
        if (!isSquare()) return false;
        return (transpose() * (*this)).approxEqual(identity(rows_), eps);
    }

    // True if A * A == A within eps (a projection, e.g. the identity, the
    // zero matrix, or P = u u^T for a unit vector u).
    bool isIdempotent(double eps = 1e-9) const {
        if (!isSquare()) return false;
        return ((*this) * (*this)).approxEqual(*this, eps);
    }
    // True if A * A == I within eps, i.e. A is its own inverse (reflections,
    // permutation matrices of swaps, the identity).
    bool isInvolutory(double eps = 1e-9) const {
        if (!isSquare()) return false;
        return ((*this) * (*this)).approxEqual(identity(rows_), eps);
    }

    // True if the matrix is symmetric and x^T A x > 0 for every non-zero x,
    // tested by attempting a Cholesky factorisation (no eigenvalues needed).
    bool isPositiveDefinite(double eps = 1e-12) const {
        if (!isSymmetric(eps)) return false;
        try {
            (void)cholesky(eps);
            return true;
        } catch (const std::domain_error&) {
            return false;
        }
    }

    // Cholesky factorisation A = L L^T for a symmetric positive-definite A.
    // Returns the lower-triangular L. About half the work of LU and needs no
    // pivoting. Throws std::invalid_argument if A is not symmetric and
    // std::domain_error if it is not positive definite.
    Matrix cholesky(double eps = 1e-12) const {
        if (!isSymmetric(eps)) throw std::invalid_argument("cholesky requires a symmetric matrix");
        const std::size_t n = rows_;
        Matrix l(n, n);
        for (std::size_t j = 0; j < n; ++j) {
            double d = (*this)(j, j);
            for (std::size_t k = 0; k < j; ++k) d -= l(j, k) * l(j, k);
            if (d <= eps) throw std::domain_error("matrix is not positive definite");
            l(j, j) = std::sqrt(d);
            for (std::size_t i = j + 1; i < n; ++i) {
                double s = (*this)(i, j);
                for (std::size_t k = 0; k < j; ++k) s -= l(i, k) * l(j, k);
                l(i, j) = s / l(j, j);
            }
        }
        return l;
    }

    // Solves A X = B for X, where B may hold several right-hand-side columns.
    // Gaussian elimination with partial pivoting and back substitution,
    // O(n^3 + n^2 k); cheaper and more accurate than inverse() * B.
    Matrix solve(const Matrix& b, double eps = 1e-12) const {
        if (!isSquare()) throw std::invalid_argument("solve requires a square matrix");
        if (b.rows_ != rows_) throw std::invalid_argument("shape mismatch in solve");
        const std::size_t n = rows_, k = b.cols_;
        Matrix a = *this;
        Matrix x = b;
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivot = col;
            for (std::size_t r = col + 1; r < n; ++r) {
                if (std::fabs(a(r, col)) > std::fabs(a(pivot, col))) pivot = r;
            }
            if (std::fabs(a(pivot, col)) < eps) throw std::domain_error("matrix is singular");
            a.swapRows(pivot, col);
            x.swapRows(pivot, col);
            for (std::size_t r = col + 1; r < n; ++r) {
                double f = a(r, col) / a(col, col);
                if (f == 0.0) continue;
                for (std::size_t c = col; c < n; ++c) a(r, c) -= f * a(col, c);
                for (std::size_t c = 0; c < k; ++c) x(r, c) -= f * x(col, c);
            }
        }
        for (std::size_t i = n; i-- > 0;) {
            for (std::size_t c = 0; c < k; ++c) {
                double sum = x(i, c);
                for (std::size_t j = i + 1; j < n; ++j) sum -= a(i, j) * x(j, c);
                x(i, c) = sum / a(i, i);
            }
        }
        return x;
    }

    // Reduced row echelon form (Gauss-Jordan with partial pivoting). Works
    // for any shape. Entries with |x| <= eps are treated as zero and written
    // back as exact zeros, so the result is clean for display. If
    // pivotCols is non-null it receives the pivot column of each non-zero
    // row, in order (its size is the numerical rank).
    Matrix rref(double eps = 1e-10, std::vector<std::size_t>* pivotCols = nullptr) const {
        Matrix a = *this;
        if (pivotCols) pivotCols->clear();
        std::size_t lead = 0;  // next row to place a pivot in
        for (std::size_t col = 0; col < cols_ && lead < rows_; ++col) {
            std::size_t pivot = lead;
            for (std::size_t r = lead + 1; r < rows_; ++r) {
                if (std::fabs(a(r, col)) > std::fabs(a(pivot, col))) pivot = r;
            }
            if (std::fabs(a(pivot, col)) <= eps) {
                for (std::size_t r = lead; r < rows_; ++r) a(r, col) = 0.0;
                continue;
            }
            a.swapRows(pivot, lead);
            const double p = a(lead, col);
            for (std::size_t c = col; c < cols_; ++c) a(lead, c) /= p;
            a(lead, col) = 1.0;
            for (std::size_t r = 0; r < rows_; ++r) {
                if (r == lead) continue;
                const double f = a(r, col);
                if (f == 0.0) continue;
                for (std::size_t c = col; c < cols_; ++c) a(r, c) -= f * a(lead, c);
                a(r, col) = 0.0;
            }
            if (pivotCols) pivotCols->push_back(col);
            ++lead;
        }
        for (double& x : a.data_) {
            if (std::fabs(x) <= eps) x = 0.0;
        }
        return a;
    }

    // Basis of the null space {x : A x = 0}, returned as the columns of a
    // cols() x k matrix where k = cols() - rank (k may be 0, giving a
    // cols() x 0 matrix). Built from rref(): each free column f yields the
    // vector with x_f = 1, the other free variables 0, and each pivot
    // variable set to minus its rref entry in column f.
    Matrix nullSpace(double eps = 1e-10) const {
        std::vector<std::size_t> pivots;
        const Matrix r = rref(eps, &pivots);
        std::vector<bool> isPivot(cols_, false);
        for (std::size_t p : pivots) isPivot[p] = true;
        Matrix basis(cols_, cols_ - pivots.size());
        std::size_t k = 0;
        for (std::size_t f = 0; f < cols_; ++f) {
            if (isPivot[f]) continue;
            basis(f, k) = 1.0;
            for (std::size_t i = 0; i < pivots.size(); ++i) basis(pivots[i], k) = -r(i, f);
            ++k;
        }
        return basis;
    }

    // Basis of the column space (range) of A, returned as the columns of a
    // rows() x rank matrix. The pivot columns found by rref() are linearly
    // independent and span the range, so the basis is made of A's own
    // original columns at those positions (not the reduced ones).
    Matrix columnSpace(double eps = 1e-10) const {
        std::vector<std::size_t> pivots;
        rref(eps, &pivots);
        Matrix basis(rows_, pivots.size());
        for (std::size_t k = 0; k < pivots.size(); ++k) {
            for (std::size_t r = 0; r < rows_; ++r) basis(r, k) = (*this)(r, pivots[k]);
        }
        return basis;
    }

    // Main diagonal as a column vector of min(rows(), cols()) entries.
    // Works for rectangular matrices; diag(m.diagonal()) rebuilds a diagonal m.
    Matrix diagonal() const {
        const std::size_t n = std::min(rows_, cols_);
        Matrix out(n, 1);
        for (std::size_t i = 0; i < n; ++i) out(i, 0) = (*this)(i, i);
        return out;
    }

    // Copies row r as a 1 x cols() matrix. Throws std::out_of_range.
    Matrix row(std::size_t r) const { return submatrix(r, 0, 1, cols_); }

    // Copies column c as a rows() x 1 matrix. Throws std::out_of_range.
    Matrix col(std::size_t c) const { return submatrix(0, c, rows_, 1); }

    // Copies the nr x nc block whose top-left corner is (r0, c0).
    // Throws std::out_of_range if the block does not fit inside the matrix.
    Matrix submatrix(std::size_t r0, std::size_t c0, std::size_t nr, std::size_t nc) const {
        if (r0 > rows_ || c0 > cols_ || nr > rows_ - r0 || nc > cols_ - c0) {
            throw std::out_of_range("submatrix block out of range");
        }
        Matrix out(nr, nc);
        for (std::size_t r = 0; r < nr; ++r) {
            for (std::size_t c = 0; c < nc; ++c) out(r, c) = (*this)(r0 + r, c0 + c);
        }
        return out;
    }

    // Reductions. sum() adds every element; rowSums() is a rows() x 1 column
    // of per-row totals and colSums() a 1 x cols() row of per-column totals;
    // mean() divides sum() by the element count (throws on an empty matrix).
    double sum() const {
        double s = 0.0;
        for (double x : data_) s += x;
        return s;
    }
    Matrix rowSums() const {
        Matrix out(rows_, 1);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c) out(r, 0) += (*this)(r, c);
        return out;
    }
    Matrix colSums() const {
        Matrix out(1, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c) out(0, c) += (*this)(r, c);
        return out;
    }
    double mean() const {
        if (data_.empty()) throw std::domain_error("mean of an empty matrix");
        return sum() / static_cast<double>(data_.size());
    }

    // Per-row and per-column averages: rowMeans() is rows() x 1 and
    // colMeans() is 1 x cols(). Both throw std::domain_error when the axis
    // being averaged over is empty (no columns / no rows respectively).
    Matrix rowMeans() const {
        if (cols_ == 0) throw std::domain_error("rowMeans of a matrix with no columns");
        Matrix out = rowSums();
        out *= 1.0 / static_cast<double>(cols_);
        return out;
    }
    Matrix colMeans() const {
        if (rows_ == 0) throw std::domain_error("colMeans of a matrix with no rows");
        Matrix out = colSums();
        out *= 1.0 / static_cast<double>(rows_);
        return out;
    }

    // Smallest / largest element, and the largest absolute value (the
    // element-wise max norm). All throw std::domain_error on an empty matrix.
    double min() const {
        if (data_.empty()) throw std::domain_error("min of an empty matrix");
        return *std::min_element(data_.begin(), data_.end());
    }
    double max() const {
        if (data_.empty()) throw std::domain_error("max of an empty matrix");
        return *std::max_element(data_.begin(), data_.end());
    }
    double maxAbs() const {
        if (data_.empty()) throw std::domain_error("maxAbs of an empty matrix");
        double best = 0.0;
        for (double x : data_) best = std::max(best, std::fabs(x));
        return best;
    }

    // Position (row, col) of the smallest / largest element; ties go to the
    // first one in row-major order. Throw std::domain_error on an empty matrix.
    std::pair<std::size_t, std::size_t> argMin() const {
        if (data_.empty()) throw std::domain_error("argMin of an empty matrix");
        std::size_t i = std::min_element(data_.begin(), data_.end()) - data_.begin();
        return {i / cols_, i % cols_};
    }
    std::pair<std::size_t, std::size_t> argMax() const {
        if (data_.empty()) throw std::domain_error("argMax of an empty matrix");
        std::size_t i = std::max_element(data_.begin(), data_.end()) - data_.begin();
        return {i / cols_, i % cols_};
    }

    // Running totals: cumSumRows() accumulates left to right along each
    // row and cumSumCols() top to bottom down each column, so the last
    // column / row equals rowSums() / colSums(). Same shape as *this.
    Matrix cumSumRows() const {
        Matrix out = *this;
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 1; c < cols_; ++c) out(r, c) += out(r, c - 1);
        return out;
    }
    Matrix cumSumCols() const {
        Matrix out = *this;
        for (std::size_t r = 1; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c) out(r, c) += out(r - 1, c);
        return out;
    }

    // Scale every row (normalizeRows) or column (normalizeCols) to unit
    // Euclidean length, e.g. to compare feature vectors by direction only.
    // Rows / columns whose norm is at most eps are left as they are rather
    // than divided by ~0.
    Matrix normalizeRows(double eps = 1e-12) const {
        Matrix out = *this;
        for (std::size_t r = 0; r < rows_; ++r) {
            double sq = 0.0;
            for (std::size_t c = 0; c < cols_; ++c) sq += out(r, c) * out(r, c);
            double n = std::sqrt(sq);
            if (n <= eps) continue;
            for (std::size_t c = 0; c < cols_; ++c) out(r, c) /= n;
        }
        return out;
    }
    Matrix normalizeCols(double eps = 1e-12) const {
        return transpose().normalizeRows(eps).transpose();
    }

    // Same elements read in row-major order, laid out as rows x cols.
    // Throws std::invalid_argument unless rows * cols == this->rows() * this->cols().
    Matrix reshape(std::size_t rows, std::size_t cols) const {
        if (rows * cols != data_.size()) throw std::invalid_argument("reshape changes element count");
        Matrix out = *this;
        out.rows_ = rows;
        out.cols_ = cols;
        return out;
    }

    // Reordering. flipRows() reverses the row order (upside down),
    // flipCols() reverses the column order (mirror), and rot90(k) rotates
    // counter-clockwise by k quarter turns (negative k turns clockwise);
    // odd k swaps the shape to cols() x rows().
    Matrix flipRows() const {
        Matrix out(rows_, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c) out(rows_ - 1 - r, c) = (*this)(r, c);
        return out;
    }
    Matrix flipCols() const {
        Matrix out(rows_, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c) out(r, cols_ - 1 - c) = (*this)(r, c);
        return out;
    }
    Matrix rot90(int k = 1) const {
        switch (((k % 4) + 4) % 4) {
            case 1: return transpose().flipRows();
            case 2: return flipRows().flipCols();
            case 3: return transpose().flipCols();
            default: return *this;
        }
    }

    // Circular shift, like numpy.roll over both axes: every element moves
    // down by dr rows and right by dc columns, wrapping around the edges.
    // Negative shifts move up / left, and shifts larger than the matrix wrap,
    // so roll(dr, dc).roll(-dr, -dc) == *this. Same shape as *this.
    Matrix roll(long dr, long dc = 0) const {
        Matrix out(rows_, cols_);
        if (data_.empty()) return out;
        auto wrap = [](long shift, std::size_t n) {
            long m = static_cast<long>(n);
            return static_cast<std::size_t>(((shift % m) + m) % m);
        };
        std::size_t sr = wrap(dr, rows_), sc = wrap(dc, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c)
                out((r + sr) % rows_, (c + sc) % cols_) = (*this)(r, c);
        return out;
    }

    // Triangular parts, like numpy's triu/tril. upperTriangle(k) keeps the
    // entries on and above the k-th diagonal (c - r >= k) and zeroes the
    // rest; lowerTriangle(k) keeps those on and below it (c - r <= k).
    // k = 0 is the main diagonal, k > 0 above it, k < 0 below it. Works on
    // any shape; the result always satisfies isUpperTriangular() /
    // isLowerTriangular() for k = 0.
    Matrix upperTriangle(long k = 0) const {
        Matrix out(rows_, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c)
                if (static_cast<long>(c) - static_cast<long>(r) >= k) out(r, c) = (*this)(r, c);
        return out;
    }
    Matrix lowerTriangle(long k = 0) const {
        Matrix out(rows_, cols_);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t c = 0; c < cols_; ++c)
                if (static_cast<long>(c) - static_cast<long>(r) <= k) out(r, c) = (*this)(r, c);
        return out;
    }

    // Determinant of the (n-1) x (n-1) matrix left after deleting row r and
    // column c. Square matrices only; throws std::out_of_range on a bad index.
    double minor(std::size_t r, std::size_t c) const {
        if (!isSquare()) throw std::invalid_argument("minor requires a square matrix");
        check(r, c);
        if (rows_ == 1) return 1.0;  // determinant of the empty matrix
        Matrix sub(rows_ - 1, cols_ - 1);
        for (std::size_t i = 0, si = 0; i < rows_; ++i) {
            if (i == r) continue;
            for (std::size_t j = 0, sj = 0; j < cols_; ++j) {
                if (j == c) continue;
                sub(si, sj++) = (*this)(i, j);
            }
            ++si;
        }
        return sub.determinant();
    }

    // Matrix of cofactors C(i, j) = (-1)^(i+j) * minor(i, j).
    Matrix cofactorMatrix() const {
        if (!isSquare()) throw std::invalid_argument("cofactorMatrix requires a square matrix");
        Matrix out(rows_, cols_);
        for (std::size_t i = 0; i < rows_; ++i)
            for (std::size_t j = 0; j < cols_; ++j)
                out(i, j) = ((i + j) % 2 ? -1.0 : 1.0) * minor(i, j);
        return out;
    }

    // Classical adjoint: the transposed cofactor matrix, so A * adj(A) =
    // det(A) * I. Unlike inverse() it is defined for singular matrices too.
    Matrix adjugate() const { return cofactorMatrix().transpose(); }

    void swapRows(std::size_t a, std::size_t b) {
        check(a, 0);
        check(b, 0);
        if (a == b) return;
        for (std::size_t c = 0; c < cols_; ++c) std::swap((*this)(a, c), (*this)(b, c));
    }

    // Copies with one row / column deleted. removeRow(r) is (rows()-1) x cols(),
    // removeCol(c) is rows() x (cols()-1). Throw std::out_of_range on a bad index.
    Matrix removeRow(std::size_t r) const {
        if (r >= rows_) throw std::out_of_range("removeRow index out of range");
        Matrix out(rows_ - 1, cols_);
        for (std::size_t i = 0, oi = 0; i < rows_; ++i) {
            if (i == r) continue;
            for (std::size_t c = 0; c < cols_; ++c) out(oi, c) = (*this)(i, c);
            ++oi;
        }
        return out;
    }
    Matrix removeCol(std::size_t c) const {
        if (c >= cols_) throw std::out_of_range("removeCol index out of range");
        Matrix out(rows_, cols_ - 1);
        for (std::size_t r = 0; r < rows_; ++r)
            for (std::size_t j = 0, oj = 0; j < cols_; ++j)
                if (j != c) out(r, oj++) = (*this)(r, j);
        return out;
    }

    // Column counterpart of swapRows(); throws std::out_of_range on a bad index.
    void swapCols(std::size_t a, std::size_t b) {
        check(0, a);
        check(0, b);
        if (a == b) return;
        for (std::size_t r = 0; r < rows_; ++r) std::swap((*this)(r, a), (*this)(r, b));
    }

    Matrix transpose() const {
        Matrix t(cols_, rows_);
        for (std::size_t r = 0; r < rows_; ++r) {
            for (std::size_t c = 0; c < cols_; ++c) t(c, r) = (*this)(r, c);
        }
        return t;
    }

    friend bool operator==(const Matrix& a, const Matrix& b) {
        return a.rows_ == b.rows_ && a.cols_ == b.cols_ && a.data_ == b.data_;
    }
    friend bool operator!=(const Matrix& a, const Matrix& b) { return !(a == b); }

    // Element-wise comparison with an absolute tolerance, for floating-point results.
    bool approxEqual(const Matrix& o, double eps = 1e-9) const {
        if (rows_ != o.rows_ || cols_ != o.cols_) return false;
        for (std::size_t i = 0; i < data_.size(); ++i) {
            if (std::fabs(data_[i] - o.data_[i]) > eps) return false;
        }
        return true;
    }

    // Prints one bracketed row per line, e.g. "[1, 2]\n[3, 4]\n".
    friend std::ostream& operator<<(std::ostream& os, const Matrix& m) {
        for (std::size_t r = 0; r < m.rows_; ++r) {
            os << '[';
            for (std::size_t c = 0; c < m.cols_; ++c) {
                if (c) os << ", ";
                os << m(r, c);
            }
            os << "]\n";
        }
        return os;
    }

private:
    std::size_t rows_ = 0;
    std::size_t cols_ = 0;
    std::vector<double> data_;

    void check(std::size_t r, std::size_t c) const {
        if (r >= rows_ || c >= cols_) throw std::out_of_range("matrix index out of range");
    }
    void requireSameShape(const Matrix& o, const char* op) const {
        if (rows_ != o.rows_ || cols_ != o.cols_) {
            throw std::invalid_argument(std::string("shape mismatch in operator") + op);
        }
    }
};

// Result of Matrix::lu(). perm[i] is the row of A that ended up in row i,
// so P A = L U with P built from perm. Factor once, then solve() cheaply for
// each new right-hand side in O(n^2) instead of O(n^3).
struct LU {
    Matrix L, U;
    std::vector<std::size_t> perm;
    int sign = 1;  // +1 or -1: parity of the row permutation

    double determinant() const {
        double d = sign;
        for (std::size_t i = 0; i < U.rows(); ++i) d *= U(i, i);
        return d;
    }

    Matrix permutation() const {
        Matrix p(perm.size(), perm.size());
        for (std::size_t i = 0; i < perm.size(); ++i) p(i, perm[i]) = 1.0;
        return p;
    }

    // Solves A X = B using forward then back substitution.
    Matrix solve(const Matrix& b) const {
        const std::size_t n = L.rows(), k = b.cols();
        if (b.rows() != n) throw std::invalid_argument("shape mismatch in LU::solve");
        Matrix x(n, k);
        for (std::size_t c = 0; c < k; ++c) {
            for (std::size_t i = 0; i < n; ++i) {
                double s = b(perm[i], c);
                for (std::size_t j = 0; j < i; ++j) s -= L(i, j) * x(j, c);
                x(i, c) = s;
            }
            for (std::size_t i = n; i-- > 0;) {
                double s = x(i, c);
                for (std::size_t j = i + 1; j < n; ++j) s -= U(i, j) * x(j, c);
                x(i, c) = s / U(i, i);
            }
        }
        return x;
    }
};

inline LU Matrix::lu(double eps) const {
    if (!isSquare()) throw std::invalid_argument("lu requires a square matrix");
    const std::size_t n = rows_;
    LU out;
    out.U = *this;
    out.L = Matrix(n, n);
    out.perm.resize(n);
    for (std::size_t i = 0; i < n; ++i) out.perm[i] = i;
    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < n; ++r) {
            if (std::fabs(out.U(r, col)) > std::fabs(out.U(pivot, col))) pivot = r;
        }
        if (std::fabs(out.U(pivot, col)) < eps) throw std::domain_error("matrix is singular");
        if (pivot != col) {
            out.U.swapRows(pivot, col);
            out.L.swapRows(pivot, col);  // only the already-filled multipliers move
            std::swap(out.perm[pivot], out.perm[col]);
            out.sign = -out.sign;
        }
        for (std::size_t r = col + 1; r < n; ++r) {
            double f = out.U(r, col) / out.U(col, col);
            out.L(r, col) = f;
            for (std::size_t c = col; c < n; ++c) out.U(r, c) -= f * out.U(col, c);
            out.U(r, col) = 0.0;
        }
    }
    for (std::size_t i = 0; i < n; ++i) out.L(i, i) = 1.0;
    return out;
}

// Result of Matrix::qr(): A == Q * R, Q^T Q == I.
struct QR {
    Matrix Q, R;
};

inline QR Matrix::qr() const {
    const std::size_t m = rows_, n = cols_;
    if (m < n) throw std::invalid_argument("qr requires rows() >= cols()");
    QR out{identity(m), *this};
    std::vector<double> v(m);
    for (std::size_t k = 0; k < n && k + 1 < m; ++k) {
        // Householder vector that zeroes R(k+1.., k).
        double norm = 0.0;
        for (std::size_t i = k; i < m; ++i) norm += out.R(i, k) * out.R(i, k);
        norm = std::sqrt(norm);
        if (norm == 0.0) continue;
        double alpha = out.R(k, k) > 0 ? -norm : norm;  // sign avoids cancellation
        for (std::size_t i = k; i < m; ++i) v[i] = out.R(i, k);
        v[k] -= alpha;
        double vv = 0.0;
        for (std::size_t i = k; i < m; ++i) vv += v[i] * v[i];
        if (vv == 0.0) continue;
        // R <- H R and Q <- Q H, with H = I - 2 v v^T / (v^T v).
        for (std::size_t c = k; c < n; ++c) {
            double dot = 0.0;
            for (std::size_t i = k; i < m; ++i) dot += v[i] * out.R(i, c);
            double f = 2.0 * dot / vv;
            for (std::size_t i = k; i < m; ++i) out.R(i, c) -= f * v[i];
        }
        for (std::size_t r = 0; r < m; ++r) {
            double dot = 0.0;
            for (std::size_t i = k; i < m; ++i) dot += out.Q(r, i) * v[i];
            double f = 2.0 * dot / vv;
            for (std::size_t i = k; i < m; ++i) out.Q(r, i) -= f * v[i];
        }
        for (std::size_t i = k + 1; i < m; ++i) out.R(i, k) = 0.0;
    }
    return out;
}

inline Matrix Matrix::leastSquares(const Matrix& b, double eps) const {
    if (b.rows() != rows_) throw std::invalid_argument("shape mismatch in leastSquares");
    const QR f = qr();  // throws if rows() < cols()
    const std::size_t n = cols_, k = b.cols();
    // Rank check relative to the largest diagonal entry of R.
    double scale = 0.0;
    for (std::size_t i = 0; i < n; ++i) scale = std::max(scale, std::fabs(f.R(i, i)));
    for (std::size_t i = 0; i < n; ++i) {
        if (std::fabs(f.R(i, i)) <= eps * std::max(scale, 1.0)) {
            throw std::domain_error("matrix does not have full column rank");
        }
    }
    const Matrix qtb = f.Q.transpose() * b;
    Matrix x(n, k);
    for (std::size_t c = 0; c < k; ++c) {
        for (std::size_t i = n; i-- > 0;) {
            double s = qtb(i, c);
            for (std::size_t j = i + 1; j < n; ++j) s -= f.R(i, j) * x(j, c);
            x(i, c) = s / f.R(i, i);
        }
    }
    return x;
}

// Result of Matrix::dominantEigen(): A v ~= value v, ||v|| == 1.
struct Eigenpair {
    double value = 0.0;
    Matrix vector;
    std::size_t iterations = 0;
};

inline Eigenpair Matrix::dominantEigen(std::size_t maxIter, double tol) const {
    if (!isSquare() || rows_ == 0) throw std::invalid_argument("dominantEigen requires a non-empty square matrix");
    const std::size_t n = rows_;
    // A non-uniform start vector is unlikely to be orthogonal to the answer.
    Matrix v(n, 1);
    for (std::size_t i = 0; i < n; ++i) v(i, 0) = 1.0 + static_cast<double>(i) / static_cast<double>(n);
    v *= 1.0 / v.frobeniusNorm();
    Eigenpair out;
    for (std::size_t it = 1; it <= maxIter; ++it) {
        Matrix w = *this * v;
        double norm = w.frobeniusNorm();
        if (norm == 0.0) {  // v is in the null space: eigenvalue 0
            out = {0.0, v, it};
            return out;
        }
        w *= 1.0 / norm;
        // Fix the sign so a negative eigenvalue does not make w flip forever.
        double dot = (w.transpose() * v)(0, 0);
        if (dot < 0) w *= -1.0;
        double change = (w - v).frobeniusNorm();
        v = std::move(w);
        if (change < tol) {
            // Rayleigh quotient gives the signed eigenvalue.
            out.value = (v.transpose() * (*this * v))(0, 0);
            out.vector = v;
            out.iterations = it;
            return out;
        }
    }
    throw std::runtime_error("power iteration did not converge");
}

}  // namespace mat
