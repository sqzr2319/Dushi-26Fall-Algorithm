// 最近点对交叉验证：分治算法与暴力算法逐项比较。
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "../src/closestpair/closestpair.hpp"

using namespace hw2;

static int failures = 0;

static void checkPoints(const char* label, const std::vector<Point>& points) {
    const PairResult brute = closestPairBruteForce(points);
    const PairResult divide = closestPairDivideConquer(points);
    const double scale = std::max(1.0, std::fabs(brute.dist2));
    const bool same = std::fabs(brute.dist2 - divide.dist2) <= 1e-9 * scale;
    if (!same || !verifyPair(points, divide)) {
        std::printf("[FAIL] %s brute=%.12g dc=%.12g\n",
                    label, brute.dist2, divide.dist2);
        ++failures;
    }
}

static void check(std::size_t n, Distribution dist, double range,
                  std::uint64_t seed) {
    const std::vector<Point> points = generatePoints(n, dist, range, seed);
    char label[128];
    std::snprintf(label, sizeof(label), "n=%zu dist=%s seed=%llu", n,
                  distributionName(dist), static_cast<unsigned long long>(seed));
    checkPoints(label, points);
}

int main() {
    const std::size_t sizes[] = {2, 3, 4, 5, 7, 8, 15, 16, 17,
                                 31, 32, 33, 64, 65, 100, 257, 500};
    const Distribution distributions[] = {
        Distribution::Uniform, Distribution::Gaussian, Distribution::Disk};
    for (std::size_t n : sizes)
        for (Distribution dist : distributions)
            for (std::uint64_t seed : {1ull, 7ull, 12345ull})
                check(n, dist, 1000.0, seed);

    std::vector<Point> line;
    for (int i = 0; i < 500; ++i)
        line.push_back(Point{static_cast<double>(i), 0.0});
    checkPoints("500 collinear points", line);

    std::vector<Point> duplicate(1000, Point{5.0, 5.0});
    const PairResult duplicateResult = closestPairDivideConquer(duplicate);
    if (!duplicateResult.found || duplicateResult.dist2 != 0.0) ++failures;

    if (failures == 0) {
        std::printf("最近点对交叉验证通过。\n");
        return 0;
    }
    std::printf("最近点对交叉验证失败：%d 项。\n", failures);
    return 1;
}
