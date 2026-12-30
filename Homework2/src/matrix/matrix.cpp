// 矩阵乘法实验：朴素算法、普通分治算法与 Strassen 算法。
#include "matrix.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#include <malloc.h>
#endif

#include "../common.hpp"

namespace hw2 {

const char* algoName(MatrixAlgo a) {
    switch (a) {
        case MatrixAlgo::Naive: return "naive";
        case MatrixAlgo::DivideConquer: return "divide-conquer";
        case MatrixAlgo::Strassen: return "strassen";
    }
    return "?";
}

std::vector<MatrixAlgo> allAlgos() {
    return {MatrixAlgo::Naive, MatrixAlgo::DivideConquer, MatrixAlgo::Strassen};
}

bool parseAlgo(const std::string& s, MatrixAlgo& out) {
    if (s == "naive" || s == "ijk") {
        out = MatrixAlgo::Naive;
        return true;
    }
    if (s == "divide-conquer" || s == "divide" || s == "dc") {
        out = MatrixAlgo::DivideConquer;
        return true;
    }
    if (s == "strassen" || s == "str") {
        out = MatrixAlgo::Strassen;
        return true;
    }
    return false;
}

static float* alignedAllocFloats(std::size_t count) {
    if (count == 0) return nullptr;
    void* p = nullptr;
#if defined(_WIN32)
    p = _aligned_malloc(count * sizeof(float), 64);
#else
    if (posix_memalign(&p, 64, count * sizeof(float)) != 0) p = nullptr;
#endif
    return static_cast<float*>(p);
}

static void alignedFreeFloats(float* p) {
#if defined(_WIN32)
    _aligned_free(p);
#else
    std::free(p);
#endif
}

Matrix allocMatrix(std::size_t n) {
    Matrix m;
    m.n = n;
    m.ld = n;
    const std::size_t bytes = n * n * sizeof(float);
    const std::size_t avail = availableMemoryBytes();
    if (avail != 0 && bytes > avail / 2) {
        std::fprintf(stderr, "[matrix] 内存不足：请求 %s，可用 %s\n",
                     humanBytes(static_cast<double>(bytes)).c_str(),
                     humanBytes(static_cast<double>(avail)).c_str());
        return m;
    }
    m.data = alignedAllocFloats(n * n);
    if (!m.data) {
        std::fprintf(stderr, "[matrix] 分配 %s 失败\n",
                     humanBytes(static_cast<double>(bytes)).c_str());
    }
    return m;
}

void freeMatrix(Matrix& m) {
    if (m.data) alignedFreeFloats(m.data);
    m.data = nullptr;
    m.n = m.ld = 0;
}

void fillRandom(Matrix& m, std::uint64_t seed) {
    Rng rng(seed);
    for (std::size_t j = 0; j < m.n; ++j)
        for (std::size_t i = 0; i < m.n; ++i)
            m.at(i, j) = static_cast<float>(rng.uniform(-1.0, 1.0));
}

void zeroMatrix(Matrix& m) {
    for (std::size_t j = 0; j < m.n; ++j)
        std::memset(m.col(j), 0, m.n * sizeof(float));
}

void copyMatrix(const Matrix& src, Matrix& dst) {
    const std::size_t n = std::min(src.n, dst.n);
    for (std::size_t j = 0; j < n; ++j)
        std::memcpy(dst.col(j), src.col(j), n * sizeof(float));
}

bool writeMatrixText(const std::string& path, const Matrix& m) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "%zu\n", m.n);
    for (std::size_t i = 0; i < m.n; ++i) {
        for (std::size_t j = 0; j < m.n; ++j)
            std::fprintf(f, "%.9g%c", m.at(i, j), j + 1 == m.n ? '\n' : ' ');
    }
    std::fclose(f);
    return true;
}

bool readMatrixText(const std::string& path, Matrix& m) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    long n = 0;
    if (std::fscanf(f, "%ld", &n) != 1 || n <= 0) {
        std::fclose(f);
        return false;
    }
    m = allocMatrix(static_cast<std::size_t>(n));
    if (!m.data) {
        std::fclose(f);
        return false;
    }
    for (std::size_t i = 0; i < m.n; ++i) {
        for (std::size_t j = 0; j < m.n; ++j) {
            if (std::fscanf(f, "%f", &m.at(i, j)) != 1) {
                freeMatrix(m);
                std::fclose(f);
                return false;
            }
        }
    }
    std::fclose(f);
    return true;
}

// 朴素三重循环，对应课件第 195 页 Matrix-Multiply。
// A、B、C 使用列优先存储，ld 是相邻两列之间的元素间隔。
static void mulNaive(float* C, const float* A, const float* B, std::size_t n,
                     std::size_t ldA, std::size_t ldB, std::size_t ldC) {
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (std::size_t k = 0; k < n; ++k)
                sum += A[k * ldA + i] * B[j * ldB + k];
            C[j * ldC + i] = sum;
        }
    }
}

static void zeroBlock(float* block, std::size_t n, std::size_t ld) {
    for (std::size_t j = 0; j < n; ++j)
        std::memset(block + j * ld, 0, n * sizeof(float));
}

static void addBlock(float* dst, const float* src, std::size_t n,
                     std::size_t ldDst, float sign = 1.0f) {
    for (std::size_t j = 0; j < n; ++j)
        for (std::size_t i = 0; i < n; ++i)
            dst[j * ldDst + i] += sign * src[j * n + i];
}

static void makeSum(float* dst, const float* X, const float* Y, std::size_t n,
                    std::size_t ldX, std::size_t ldY, float signY) {
    for (std::size_t j = 0; j < n; ++j)
        for (std::size_t i = 0; i < n; ++i)
            dst[j * n + i] = X[j * ldX + i] + signY * Y[j * ldY + i];
}

// 普通分治：四个输出块分别由两个递归乘积相加得到，共 8 个子问题。
static void mulDivide(float* C, const float* A, const float* B, std::size_t n,
                      std::size_t ldA, std::size_t ldB, std::size_t ldC,
                      std::size_t base) {
    if (n <= base) {
        mulNaive(C, A, B, n, ldA, ldB, ldC);
        return;
    }

    const std::size_t h = n / 2;
    const float* A11 = A;
    const float* A12 = A + h * ldA;
    const float* A21 = A + h;
    const float* A22 = A + h + h * ldA;
    const float* B11 = B;
    const float* B12 = B + h * ldB;
    const float* B21 = B + h;
    const float* B22 = B + h + h * ldB;
    float* C11 = C;
    float* C12 = C + h * ldC;
    float* C21 = C + h;
    float* C22 = C + h + h * ldC;

    zeroBlock(C11, h, ldC);
    zeroBlock(C12, h, ldC);
    zeroBlock(C21, h, ldC);
    zeroBlock(C22, h, ldC);

    std::vector<float> product(h * h);
    auto accumulateProduct = [&](const float* X, const float* Y,
                                 std::size_t ldX, std::size_t ldY,
                                 float* dst) {
        std::fill(product.begin(), product.end(), 0.0f);
        mulDivide(product.data(), X, Y, h, ldX, ldY, h, base);
        addBlock(dst, product.data(), h, ldC);
    };

    accumulateProduct(A11, B11, ldA, ldB, C11);
    accumulateProduct(A12, B21, ldA, ldB, C11);
    accumulateProduct(A11, B12, ldA, ldB, C12);
    accumulateProduct(A12, B22, ldA, ldB, C12);
    accumulateProduct(A21, B11, ldA, ldB, C21);
    accumulateProduct(A22, B21, ldA, ldB, C21);
    accumulateProduct(A21, B12, ldA, ldB, C22);
    accumulateProduct(A22, B22, ldA, ldB, C22);
}

// Strassen 的七个乘积与课件第 203 页一致：
// P1=a(f-h), P2=(a+b)h, P3=(c+d)e, P4=d(g-e),
// P5=(a+d)(e+h), P6=(b-d)(g+h), P7=(a-c)(e+f)。
static void mulStrassen(float* C, const float* A, const float* B, std::size_t n,
                        std::size_t ldA, std::size_t ldB, std::size_t ldC,
                        std::size_t base) {
    if (n <= base) {
        mulNaive(C, A, B, n, ldA, ldB, ldC);
        return;
    }

    const std::size_t h = n / 2;
    const float* a = A;
    const float* b = A + h * ldA;
    const float* c = A + h;
    const float* d = A + h + h * ldA;
    const float* e = B;
    const float* f = B + h * ldB;
    const float* g = B + h;
    const float* hh = B + h + h * ldB;
    float* r = C;
    float* s = C + h * ldC;
    float* t = C + h;
    float* u = C + h + h * ldC;

    std::vector<float> p1(h * h), p2(h * h), p3(h * h), p4(h * h),
                        p5(h * h), p6(h * h), p7(h * h), x(h * h), y(h * h);
    auto product = [&](float* out, const float* X, const float* Y,
                       std::size_t ldX, std::size_t ldY) {
        std::fill(out, out + h * h, 0.0f);
        mulStrassen(out, X, Y, h, ldX, ldY, h, base);
    };

    makeSum(y.data(), f, hh, h, ldB, ldB, -1.0f);
    product(p1.data(), a, y.data(), ldA, h);
    makeSum(x.data(), a, b, h, ldA, ldA, 1.0f);
    product(p2.data(), x.data(), hh, h, ldB);
    makeSum(x.data(), c, d, h, ldA, ldA, 1.0f);
    product(p3.data(), x.data(), e, h, ldB);
    makeSum(y.data(), g, e, h, ldB, ldB, -1.0f);
    product(p4.data(), d, y.data(), ldA, h);
    makeSum(x.data(), a, d, h, ldA, ldA, 1.0f);
    makeSum(y.data(), e, hh, h, ldB, ldB, 1.0f);
    product(p5.data(), x.data(), y.data(), h, h);
    makeSum(x.data(), b, d, h, ldA, ldA, -1.0f);
    makeSum(y.data(), g, hh, h, ldB, ldB, 1.0f);
    product(p6.data(), x.data(), y.data(), h, h);
    makeSum(x.data(), a, c, h, ldA, ldA, -1.0f);
    makeSum(y.data(), e, f, h, ldB, ldB, 1.0f);
    product(p7.data(), x.data(), y.data(), h, h);

    for (std::size_t j = 0; j < h; ++j) {
        for (std::size_t i = 0; i < h; ++i) {
            const std::size_t q = j * h + i;
            r[j * ldC + i] = p5[q] + p4[q] - p2[q] + p6[q];
            s[j * ldC + i] = p1[q] + p2[q];
            t[j * ldC + i] = p3[q] + p4[q];
            u[j * ldC + i] = p5[q] + p1[q] - p3[q] - p7[q];
        }
    }
}

static std::size_t nextPowerOfTwo(std::size_t n) {
    std::size_t p = 1;
    while (p < n) p <<= 1;
    return p;
}

static void paddedCopy(const Matrix& src, Matrix& dst) {
    zeroMatrix(dst);
    for (std::size_t j = 0; j < src.n; ++j)
        std::memcpy(dst.col(j), src.col(j), src.n * sizeof(float));
}

static void multiplyPadded(const Matrix& A, const Matrix& B, Matrix& C,
                           std::size_t base, bool strassen) {
    const std::size_t N = nextPowerOfTwo(A.n);
    Matrix Ap = allocMatrix(N);
    Matrix Bp = allocMatrix(N);
    Matrix Cp = allocMatrix(N);
    if (!Ap.data || !Bp.data || !Cp.data) {
        freeMatrix(Ap);
        freeMatrix(Bp);
        freeMatrix(Cp);
        return;
    }
    paddedCopy(A, Ap);
    paddedCopy(B, Bp);
    zeroMatrix(Cp);
    if (strassen) {
        mulStrassen(Cp.data, Ap.data, Bp.data, N, N, N, N,
                    std::max<std::size_t>(1, base));
    } else {
        mulDivide(Cp.data, Ap.data, Bp.data, N, N, N, N,
                  std::max<std::size_t>(1, base));
    }
    for (std::size_t j = 0; j < A.n; ++j)
        std::memcpy(C.col(j), Cp.col(j), A.n * sizeof(float));
    freeMatrix(Ap);
    freeMatrix(Bp);
    freeMatrix(Cp);
}

BenchResult runAlgo(MatrixAlgo algo, const Matrix& A, const Matrix& B, Matrix& C,
                    const BenchOptions& opt) {
    BenchResult result;
    if (!A.data || !B.data || !C.data || A.n != B.n || A.n != C.n) return result;

    auto runOnce = [&]() {
        zeroMatrix(C);
        switch (algo) {
            case MatrixAlgo::Naive:
                mulNaive(C.data, A.data, B.data, A.n, A.ld, B.ld, C.ld);
                break;
            case MatrixAlgo::DivideConquer:
                multiplyPadded(A, B, C, opt.strassenBase, false);
                break;
            case MatrixAlgo::Strassen:
                multiplyPadded(A, B, C, opt.strassenBase, true);
                break;
        }
    };

    Stopwatch stopwatch;
    for (int r = 0; r < std::max(1, opt.repeats); ++r) {
        stopwatch.start();
        runOnce();
        stopwatch.stop();
        stopwatch.accumulate();
    }
    result.seconds = stopwatch.best();
    result.peakBytes = peakMemoryBytes();
    result.ops = theoreticalOps(algo, A.n, opt.strassenBase);
    result.ok = true;
    return result;
}

void compareMatrix(const Matrix& X, const Matrix& Y, double& maxAbs, double& maxRel) {
    maxAbs = 0.0;
    maxRel = 0.0;
    for (std::size_t j = 0; j < X.n; ++j) {
        for (std::size_t i = 0; i < X.n; ++i) {
            const double x = static_cast<double>(X.at(i, j));
            const double y = static_cast<double>(Y.at(i, j));
            const double d = std::fabs(x - y);
            maxAbs = std::max(maxAbs, d);
            maxRel = std::max(maxRel, d / std::max(1.0, std::fabs(x)));
        }
    }
}

static void operationCountRec(std::size_t n, std::size_t base,
                              std::size_t branches, OpCount& out) {
    if (n <= base) {
        const std::uint64_t n64 = static_cast<std::uint64_t>(n);
        out.mul += n64 * n64 * n64;
        out.add += n64 * n64 * (n64 - 1);
        return;
    }
    const std::size_t h = n / 2;
    out.add += static_cast<std::uint64_t>(branches == 7 ? 18 : 8) * h * h;
    for (std::size_t i = 0; i < branches; ++i)
        operationCountRec(h, base, branches, out);
}

OpCount theoreticalOps(MatrixAlgo algo, std::size_t n, std::size_t base) {
    OpCount result;
    if (algo == MatrixAlgo::Naive) {
        const std::uint64_t n64 = static_cast<std::uint64_t>(n);
        result.mul = n64 * n64 * n64;
        result.add = n64 * n64 * (n64 - 1);
        return result;
    }
    operationCountRec(nextPowerOfTwo(n), std::max<std::size_t>(1, base),
                      algo == MatrixAlgo::Strassen ? 7 : 8, result);
    return result;
}

void printSubMatrix(const Matrix& m, std::size_t k) {
    const std::size_t r = std::min(k, m.n);
    for (std::size_t i = 0; i < r; ++i) {
        for (std::size_t j = 0; j < r; ++j)
            std::printf("%9.4f ", m.at(i, j));
        std::printf("\n");
    }
}

}  // namespace hw2
