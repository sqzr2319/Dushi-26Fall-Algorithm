// 平面最近点对：暴力算法与分治算法。
#include "closestpair.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <numeric>
#include <sstream>

#include "../common.hpp"

namespace hw2 {

double PairResult::dist() const { return std::sqrt(dist2); }

static double dist2Of(const Point& a, const Point& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

bool verifyPair(const std::vector<Point>& pts, const PairResult& r) {
    if (!r.found) return pts.size() < 2;
    if (r.i >= pts.size() || r.j >= pts.size() || r.i == r.j) return false;
    const double actual = dist2Of(pts[r.i], pts[r.j]);
    const double scale = std::max(1.0, std::fabs(r.dist2));
    return std::fabs(actual - r.dist2) <= 1e-9 * scale;
}

bool parseDistribution(const std::string& s, Distribution& out) {
    if (s == "uniform" || s == "u" || s == "均匀") {
        out = Distribution::Uniform;
        return true;
    }
    if (s == "gaussian" || s == "g" || s == "正态") {
        out = Distribution::Gaussian;
        return true;
    }
    if (s == "disk" || s == "d" || s == "圆盘") {
        out = Distribution::Disk;
        return true;
    }
    return false;
}

const char* distributionName(Distribution d) {
    switch (d) {
        case Distribution::Uniform: return "uniform";
        case Distribution::Gaussian: return "gaussian";
        case Distribution::Disk: return "disk";
    }
    return "?";
}

std::vector<Point> generatePoints(std::size_t n, Distribution dist,
                                  double range, std::uint64_t seed) {
    std::vector<Point> pts(n);
    Rng rng(seed);
    if (range <= 0.0) range = 1.0;

    switch (dist) {
        case Distribution::Uniform:
            for (Point& p : pts) {
                p.x = rng.uniform(0.0, range);
                p.y = rng.uniform(0.0, range);
            }
            break;
        case Distribution::Gaussian: {
            const double sigma = range / 8.0;
            const double center = range / 2.0;
            constexpr double pi = 3.14159265358979323846;
            for (Point& p : pts) {
                double u1 = std::max(rng.nextDouble(), 1e-300);
                const double u2 = rng.nextDouble();
                const double radius = std::sqrt(-2.0 * std::log(u1));
                p.x = center + sigma * radius * std::cos(2.0 * pi * u2);
                p.y = center + sigma * radius * std::sin(2.0 * pi * u2);
            }
            break;
        }
        case Distribution::Disk: {
            constexpr double pi = 3.14159265358979323846;
            const double radius = range / 2.0;
            for (Point& p : pts) {
                const double r = radius * std::sqrt(rng.nextDouble());
                const double theta = 2.0 * pi * rng.nextDouble();
                p.x = radius + r * std::cos(theta);
                p.y = radius + r * std::sin(theta);
            }
            break;
        }
    }
    return pts;
}

std::vector<Point> generatePointsWithKnownPair(std::size_t n, double range,
                                               double targetGap, std::uint64_t seed) {
    std::vector<Point> pts = generatePoints(n, Distribution::Uniform, range, seed);
    if (n >= 2) {
        pts[0] = Point{range * 0.5, range * 0.5};
        pts[1] = Point{range * 0.5 + targetGap, range * 0.5};
    }
    return pts;
}

bool writePointsText(const std::string& path, const std::vector<Point>& pts) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "%zu\n", pts.size());
    for (const Point& p : pts)
        std::fprintf(f, "%.17g %.17g\n", p.x, p.y);
    std::fclose(f);
    return true;
}

bool readPointsText(const std::string& path, std::vector<Point>& pts) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    pts.clear();

    // The first nonempty, noncomment line is either a count or the first point.
    char buffer[4096];
    bool firstDataLine = true;
    long long declared = -1;
    while (std::fgets(buffer, sizeof(buffer), f) != nullptr) {
        std::string line(buffer);
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        std::istringstream input(line);
        std::vector<double> values;
        double value = 0.0;
        while (input >> value) values.push_back(value);
        if (values.empty()) continue;

        if (firstDataLine) {
            firstDataLine = false;
            const bool isCount = values.size() == 1 && values[0] >= 0.0 &&
                                 std::floor(values[0]) == values[0] &&
                                 values[0] <= static_cast<double>(std::numeric_limits<long long>::max());
            if (isCount) {
                declared = static_cast<long long>(values[0]);
                if (declared > 0) pts.reserve(static_cast<std::size_t>(declared));
                continue;
            }
        }

        if (values.size() != 2) {
            std::fclose(f);
            return false;
        }
        pts.push_back(Point{values[0], values[1]});
        if (declared >= 0 && pts.size() == static_cast<std::size_t>(declared)) break;
    }

    const bool ok = !firstDataLine &&
                    (declared < 0 || pts.size() == static_cast<std::size_t>(declared));
    std::fclose(f);
    return ok;
}

static const char kMagic[8] = {'H', 'W', '2', 'P', 'T', 'S', '0', '1'};

bool writePointsBinary(const std::string& path, const std::vector<Point>& pts) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const std::uint64_t n = pts.size();
    bool ok = std::fwrite(kMagic, 1, sizeof(kMagic), f) == sizeof(kMagic);
    ok = ok && std::fwrite(&n, sizeof(n), 1, f) == 1;
    ok = ok && (n == 0 || std::fwrite(pts.data(), sizeof(Point), n, f) == n);
    std::fclose(f);
    return ok;
}

bool readPointsBinary(const std::string& path, std::vector<Point>& pts) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    char magic[sizeof(kMagic)] = {};
    std::uint64_t n = 0;
    const bool header = std::fread(magic, 1, sizeof(magic), f) == sizeof(magic) &&
                        std::memcmp(magic, kMagic, sizeof(kMagic)) == 0 &&
                        std::fread(&n, sizeof(n), 1, f) == 1;
    if (!header) {
        std::fclose(f);
        return false;
    }
    pts.assign(static_cast<std::size_t>(n), Point{});
    const bool ok = n == 0 || std::fread(pts.data(), sizeof(Point), n, f) == n;
    std::fclose(f);
    return ok;
}

bool readPointsAuto(const std::string& path, std::vector<Point>& pts) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    char magic[sizeof(kMagic)] = {};
    const bool binary = std::fread(magic, 1, sizeof(magic), f) == sizeof(magic) &&
                        std::memcmp(magic, kMagic, sizeof(kMagic)) == 0;
    std::fclose(f);
    return binary ? readPointsBinary(path, pts) : readPointsText(path, pts);
}

PairResult closestPairBruteForce(const std::vector<Point>& pts, std::size_t maxPoints) {
    PairResult result;
    const std::size_t n = pts.size();
    if (n < 2 || (maxPoints != 0 && n > maxPoints)) return result;
    const double start = nowSeconds();
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            const double d = dist2Of(pts[i], pts[j]);
            if (d < best) {
                best = d;
                result.i = i;
                result.j = j;
            }
        }
    }
    result.found = true;
    result.dist2 = best;
    result.seconds = nowSeconds() - start;
    return result;
}

namespace {

struct DivideConquer {
    const Point* points = nullptr;
    double best = std::numeric_limits<double>::infinity();
    std::size_t bestI = 0;
    std::size_t bestJ = 0;

    double solve(std::size_t lo, std::size_t hi,
                 std::vector<std::size_t>& byY) {
        const std::size_t n = hi - lo;
        if (n <= 3) {
            for (std::size_t i = lo; i < hi; ++i)
                for (std::size_t j = i + 1; j < hi; ++j) {
                    const double d = dist2Of(points[i], points[j]);
                    if (d < best) {
                        best = d;
                        bestI = i;
                        bestJ = j;
                    }
                }
            std::sort(byY.begin(), byY.end(), [&](std::size_t a, std::size_t b) {
                return points[a].y < points[b].y ||
                       (points[a].y == points[b].y && points[a].x < points[b].x);
            });
            return best;
        }

        const std::size_t mid = lo + n / 2;
        const double midX = points[mid].x;
        std::vector<std::size_t> leftY;
        std::vector<std::size_t> rightY;
        leftY.reserve(mid - lo);
        rightY.reserve(hi - mid);
        for (std::size_t index : byY)
            (index < mid ? leftY : rightY).push_back(index);

        solve(lo, mid, leftY);
        solve(mid, hi, rightY);
        byY.clear();
        byY.reserve(n);
        std::merge(leftY.begin(), leftY.end(), rightY.begin(), rightY.end(),
                   std::back_inserter(byY), [&](std::size_t a, std::size_t b) {
                       return points[a].y < points[b].y ||
                              (points[a].y == points[b].y && points[a].x < points[b].x);
                   });

        // A zero distance is optimal; skipping the strip avoids a quadratic
        // scan on inputs containing many coincident points.
        if (best == 0.0) return best;
        const double d = std::sqrt(best);
        std::vector<std::size_t> strip;
        strip.reserve(n);
        for (std::size_t index : byY)
            if (std::fabs(points[index].x - midX) <= d) strip.push_back(index);

        for (std::size_t i = 0; i < strip.size(); ++i) {
            for (std::size_t j = i + 1; j < strip.size(); ++j) {
                const double dy = points[strip[j]].y - points[strip[i]].y;
                if (dy * dy > best) break;
                const double candidate = dist2Of(points[strip[i]], points[strip[j]]);
                if (candidate < best) {
                    best = candidate;
                    bestI = strip[i];
                    bestJ = strip[j];
                    if (best == 0.0) return best;
                }
            }
        }
        return best;
    }
};

}  // namespace

PairResult closestPairDivideConquer(const std::vector<Point>& pts) {
    PairResult result;
    if (pts.size() < 2) return result;
    const double start = nowSeconds();

    std::vector<std::size_t> byX(pts.size());
    std::iota(byX.begin(), byX.end(), 0);
    std::sort(byX.begin(), byX.end(), [&](std::size_t a, std::size_t b) {
        return pts[a].x < pts[b].x ||
               (pts[a].x == pts[b].x && pts[a].y < pts[b].y);
    });
    std::vector<Point> sorted(pts.size());
    for (std::size_t i = 0; i < pts.size(); ++i) sorted[i] = pts[byX[i]];

    std::vector<std::size_t> byY(pts.size());
    std::iota(byY.begin(), byY.end(), 0);
    std::sort(byY.begin(), byY.end(), [&](std::size_t a, std::size_t b) {
        return sorted[a].y < sorted[b].y ||
               (sorted[a].y == sorted[b].y && sorted[a].x < sorted[b].x);
    });

    DivideConquer solver;
    solver.points = sorted.data();
    solver.solve(0, sorted.size(), byY);
    result.found = true;
    result.i = byX[solver.bestI];
    result.j = byX[solver.bestJ];
    result.dist2 = solver.best;
    result.seconds = nowSeconds() - start;
    return result;
}

}  // namespace hw2
