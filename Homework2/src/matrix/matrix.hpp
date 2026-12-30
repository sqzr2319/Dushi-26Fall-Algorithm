// =============================================================================
//  matrix.hpp  --  矩阵乘法实验：算法接口
//  Homework 2  题 1(二选一之"比较不同的矩阵乘法")
//
//  实现课件中要求比较的三种矩阵乘法算法：
//    MM_NAIVE     : 朴素三重循环                              T(n) = Θ(n^3)
//    MM_DIVIDE    : 普通分治，8 次子矩阵乘法                  T(n) = Θ(n^3)
//    MM_STRASSEN  : Strassen 分治，7 次子矩阵乘法              T(n) = Θ(n^lg 7)
// =============================================================================
#ifndef HOMEWORK2_MATRIX_HPP
#define HOMEWORK2_MATRIX_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hw2 {

// 运算强度计数器：用于验证"Strassen 只做 7/8 的乘法"这一理论结论
struct OpCount {
    std::uint64_t mul = 0;  // 乘法次数
    std::uint64_t add = 0;  // 加法/减法次数
};

enum class MatrixAlgo {
    Naive,
    DivideConquer,
    Strassen,
};

const char* algoName(MatrixAlgo a);
std::vector<MatrixAlgo> allAlgos();
bool parseAlgo(const std::string& s, MatrixAlgo& out);

// 以列优先(column-major)方式存放的 n x n 矩阵：
//   element(i, j) = data[j * ld + i]
// 这样每一列在内存中连续，i-k-j 循环次序的内层循环即可顺序访存。
struct Matrix {
    std::size_t n = 0;   // 逻辑阶数
    std::size_t ld = 0;  // leading dimension（列之间间隔的元素个数）
    float* data = nullptr;

    float* col(std::size_t j) { return data + j * ld; }
    const float* col(std::size_t j) const { return data + j * ld; }
    float& at(std::size_t i, std::size_t j) { return data[j * ld + i]; }
    float at(std::size_t i, std::size_t j) const { return data[j * ld + i]; }
};

// n x n 的列优先缓冲区（ld == n）
Matrix allocMatrix(std::size_t n);
void freeMatrix(Matrix& m);
void fillRandom(Matrix& m, std::uint64_t seed);
void zeroMatrix(Matrix& m);
void copyMatrix(const Matrix& src, Matrix& dst);

// 以十进制文本写出：第一行 "n"，随后每行 n 个数，共 n 行
bool writeMatrixText(const std::string& path, const Matrix& m);
// 读取 writeMatrixText 写出的文本文件
bool readMatrixText(const std::string& path, Matrix& m);

// 基准测试：每种算法独立计时 repeats 次取最小值。C 必须是已分配好的 n x n 矩阵。
//   strassenBase: Strassen 的递归基（当子问题阶数 <= 该值时直接三重循环）
struct BenchOptions {
    std::uint64_t seed = 20260928ull;
    int repeats = 1;
    std::size_t strassenBase = 64;
};

struct BenchResult {
    double seconds = 0.0;      // 重复运行中的最小耗时
    OpCount ops;               // 该算法实际执行的乘/加次数
    std::size_t peakBytes = 0; // 该算法运行期间的进程峰值内存
    bool ok = false;
};

BenchResult runAlgo(MatrixAlgo algo, const Matrix& A, const Matrix& B, Matrix& C,
                    const BenchOptions& opt);

// 一致性校验：maxAbsDiff / maxRelDiff
void compareMatrix(const Matrix& X, const Matrix& Y, double& maxAbs, double& maxRel);

// 理论运算量（不实际计算，直接由算法递推式给出）
OpCount theoreticalOps(MatrixAlgo algo, std::size_t n, std::size_t strassenBase);

// 打印矩阵前 k x k 个元素（调试/报告用）
void printSubMatrix(const Matrix& m, std::size_t k);

}  // namespace hw2

#endif  // HOMEWORK2_MATRIX_HPP
