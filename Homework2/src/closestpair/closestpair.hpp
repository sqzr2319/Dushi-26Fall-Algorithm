// =============================================================================
//  closestpair.hpp  --  平面最近点对：数据结构与算法接口
//  Homework 2  题 2
//
//  要求：
//    * 实现 Θ(n lg n) 的分治算法（课件 Foundations.pdf 212-222 页）；
//    * 能随机生成大量平面点（要求可达到一千万个点）；
//    * 有方便测试的界面或命令行，能读入含平面点位置信息的文本文件；
//    * 分析比较 Θ(n²) 与 Θ(n lg n) 在不同规模下的实际运行时间。
//
//  本文件与 closestpair.cpp 中的算法均为自行实现。
// =============================================================================
#ifndef HOMEWORK2_CLOSESTPAIR_HPP
#define HOMEWORK2_CLOSESTPAIR_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hw2 {

// -----------------------------------------------------------------------------
//  点
// -----------------------------------------------------------------------------
struct Point {
    double x = 0.0;
    double y = 0.0;
};

// 最近点对结果：返回"距离的平方"以避免开方带来的一点点额外误差，
// 同时把参与最近点对的两个下标一并返回（下标是调用者数组中的下标）。
struct PairResult {
    bool found = false;
    std::size_t i = 0;   // 第一个点的下标
    std::size_t j = 0;   // 第二个点的下标
    double dist2 = 0.0;  // 两点距离的平方
    double seconds = 0.0;

    double dist() const;  // 实际距离
};

// -----------------------------------------------------------------------------
//  随机点生成
// -----------------------------------------------------------------------------
//  分布：
//    Uniform  —— 在 [0, range) x [0, range) 上均匀分布
//    Gaussian —— 以 (range/2, range/2) 为中心的二维正态分布（σ = range/8）
//    Disk     —— 在半径 range/2 的圆盘内均匀分布
enum class Distribution { Uniform, Gaussian, Disk };

bool parseDistribution(const std::string& s, Distribution& out);
const char* distributionName(Distribution d);

// 生成 n 个点（确定性可复现：同一 seed 得到同一组点）
std::vector<Point> generatePoints(std::size_t n, Distribution dist,
                                  double range, std::uint64_t seed);

// 生成 n 个点，且保证存在一对距离不超过 targetGap 的点（用于构造"有解"用例）
std::vector<Point> generatePointsWithKnownPair(std::size_t n, double range,
                                               double targetGap, std::uint64_t seed);

// -----------------------------------------------------------------------------
//  文件输入输出
// -----------------------------------------------------------------------------
//  文本格式（空格/换行分隔，每行一个点；'#' 起始的行为注释）：
//      第一行：点数 n
//      随后 n 行：x y
//  也接受"每行 x y 且无首行 n"的格式（自动识别）。
bool readPointsText(const std::string& path, std::vector<Point>& pts);
bool writePointsText(const std::string& path, const std::vector<Point>& pts);

// 二进制格式（用于千万级规模的快速读写；文件头为魔数 "HW2PTS01" + n）
bool readPointsBinary(const std::string& path, std::vector<Point>& pts);
bool writePointsBinary(const std::string& path, const std::vector<Point>& pts);

// 自动识别文本/二进制
bool readPointsAuto(const std::string& path, std::vector<Point>& pts);

// -----------------------------------------------------------------------------
//  算法一：分治算法，Θ(n lg n)
// -----------------------------------------------------------------------------
//  思路（课件 212-222 页）：
//    1. 按 x 排序后用中位竖线 l 把点集均分为左右两半；
//    2. 递归求出左右两半的最近距离 d = min(dL, dR)；
//    3. 只考察距离 l 不超过 d 的"中缝"内的点，按 y 排序后对每个点
//       只需检查其后常数个点 —— 因为在宽 2d 的带内，每个 d x 2d 的
//       半开口矩形最多包含 6 个点，故只需常数次比较；
//    4. 合并得到最终答案。
//  递归式 T(n) = 2T(n/2) + Θ(n) => T(n) = Θ(n lg n)。
//
//  实现上先把点按 x 排序，并递归返回按 y 有序的子序列（归并排序的思想），
//  从而避免每层重新排序，保证整体 Θ(n lg n)。
PairResult closestPairDivideConquer(const std::vector<Point>& pts);

// -----------------------------------------------------------------------------
//  算法二：暴力枚举，Θ(n²)
// -----------------------------------------------------------------------------
PairResult closestPairBruteForce(const std::vector<Point>& pts,
                                 std::size_t maxPoints = 0);  // maxPoints=0 表示不限制

// -----------------------------------------------------------------------------
//  校验工具
// -----------------------------------------------------------------------------
bool verifyPair(const std::vector<Point>& pts, const PairResult& r);

}  // namespace hw2

#endif  // HOMEWORK2_CLOSESTPAIR_HPP
