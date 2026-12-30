// 平面最近点对实验的命令行程序。
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

#include "../common.hpp"
#include "closestpair.hpp"

using namespace hw2;

static void printUsage() {
    std::printf(R"(用法: closestpair [选项]

输入:
  --file <path>        读入文本或本程序生成的二进制点文件
  --gen <n>            随机生成 n 个点
  --n <n>              同 --gen

生成参数:
  --dist <name>        uniform（默认）、gaussian、disk
  --range <v>          坐标范围 [0,v)，默认 1000000
  --seed <v>           随机种子，默认 20260928
  --known-gap <v>      构造一对已知距离的点

算法:
  --algo <list>        dc（分治）或 brute（暴力），逗号分隔
  --brute-limit <n>    暴力算法的规模上限，默认 20000

输出:
  --save <path>        按后缀保存点文件
  --save-text <path>   保存文本点文件
  --save-bin <path>    保存二进制点文件
  --sweep <list>       规模扫描
  --trials <k>         每个规模重复 k 次取最优
  --csv <file>         输出 CSV
  --verify             用暴力算法交叉验证
  --quiet              只输出 CSV
  -h, --help           显示帮助

示例:
  closestpair --gen 1000 --algo dc,brute --verify
  closestpair --sweep 1000,10000,100000,1000000 --algo dc,brute --csv cp.csv
  closestpair --file points.txt --algo dc
)"); 
}

struct Row {
    std::size_t n = 0;
    std::string dist;
    std::string algo;
    double seconds = 0.0;
    double closest = 0.0;
    bool ok = false;
};

static void writeCsvRow(std::FILE* f, const Row& row) {
    std::fprintf(f, "%zu,%s,%s,%.6f,%.12g,%d\n", row.n, row.dist.c_str(),
                 row.algo.c_str(), row.seconds, row.closest, row.ok ? 1 : 0);
}

static void printResult(const std::string& name, const std::vector<Point>& pts,
                        const PairResult& result, bool quiet) {
    if (quiet) return;
    if (!result.found) {
        std::printf("  %-8s : 跳过\n", name.c_str());
        return;
    }
    std::printf("  %-8s : 距离 = %.10g   时间 = %.6f s   %.1f ns/点\n",
                name.c_str(), result.dist(), result.seconds,
                result.seconds * 1e9 / std::max<std::size_t>(1, pts.size()));
}

static bool runOne(std::size_t n, Distribution dist, double range,
                   std::uint64_t seed, double knownGap,
                   const std::vector<std::string>& algos, std::size_t bruteLimit,
                   int trials, bool quiet, bool verify,
                   std::vector<Row>& rows, std::FILE* csv,
                   const std::string& saveText, const std::string& saveBin,
                   const std::vector<Point>* input = nullptr) {
    std::vector<Point> points = input ? *input : (knownGap > 0.0
        ? generatePointsWithKnownPair(n, range, knownGap, seed)
        : generatePoints(n, dist, range, seed));
    if (!saveText.empty()) writePointsText(saveText, points);
    if (!saveBin.empty()) writePointsBinary(saveBin, points);

    double reference = -1.0;
    for (const std::string& name : algos) {
        PairResult best;
        if (name == "brute") {
            if (n > bruteLimit) continue;
            for (int t = 0; t < trials; ++t) {
                PairResult candidate = closestPairBruteForce(points);
                if (t == 0 || candidate.seconds < best.seconds) best = candidate;
            }
        } else if (name == "dc" || name == "divide-conquer") {
            for (int t = 0; t < trials; ++t) {
                PairResult candidate = closestPairDivideConquer(points);
                if (t == 0 || candidate.seconds < best.seconds) best = candidate;
            }
        } else {
            std::fprintf(stderr, "[closestpair] 未知算法 '%s'\n", name.c_str());
            continue;
        }

        bool ok = verifyPair(points, best);
        if (reference < 0.0) {
            reference = best.dist2;
        } else {
            const double scale = std::max(1.0, std::fabs(reference));
            ok = ok && std::fabs(best.dist2 - reference) <= 1e-9 * scale;
        }
        printResult(name, points, best, quiet);
        Row row{n, distributionName(dist), name, best.seconds, best.dist(), ok};
        rows.push_back(row);
        if (csv) writeCsvRow(csv, row);
    }

    if (verify && n <= bruteLimit) {
        PairResult brute = closestPairBruteForce(points);
        PairResult divide = closestPairDivideConquer(points);
        const double scale = std::max(1.0, std::fabs(brute.dist2));
        const bool same = std::fabs(brute.dist2 - divide.dist2) <= 1e-9 * scale;
        if (!quiet)
            std::printf("  [校验] brute 与 divide-conquer：%s\n", same ? "一致" : "不一致");
        if (!same) return false;
    }
    return true;
}

int main(int argc, char** argv) {
    Args args(argc, argv);
    if (args.has("-h") || args.has("--help")) {
        printUsage();
        return 0;
    }

    const bool quiet = args.has("--quiet");
    const bool verify = args.has("--verify");
    const int trials = std::max(1, static_cast<int>(args.getInt("--trials", 1)));
    const std::size_t bruteLimit =
        static_cast<std::size_t>(std::max(1L, args.getInt("--brute-limit", 20000)));
    const double range = args.getDouble("--range", 1000000.0);
    const double knownGap = args.getDouble("--known-gap", 0.0);
    const std::uint64_t seed =
        static_cast<std::uint64_t>(args.getInt("--seed", 20260928));

    Distribution distribution = Distribution::Uniform;
    if (args.has("--dist") &&
        !parseDistribution(args.get("--dist"), distribution)) {
        std::fprintf(stderr, "[closestpair] 未知分布 '%s'\n", args.get("--dist").c_str());
        return 1;
    }

    std::vector<std::string> algos;
    const std::string list = args.get("--algo", "");
    if (list.empty()) {
        algos = {"dc", "brute"};
    } else {
        algos = splitList(list);
    }

    std::FILE* csv = nullptr;
    if (args.has("--csv")) {
        csv = std::fopen(args.get("--csv").c_str(), "wb");
        if (!csv) return 1;
        std::fprintf(csv, "n,dist,algo,seconds,closest_dist,ok\n");
    }

    std::string saveText = args.get("--save-text", "");
    std::string saveBin = args.get("--save-bin", "");
    const std::string save = args.get("--save", "");
    if (!save.empty()) {
        const bool binary = save.size() >= 4 &&
            (save.substr(save.size() - 4) == ".bin" || save.substr(save.size() - 4) == ".dat");
        if (binary) saveBin = save;
        else saveText = save;
    }

    std::vector<Row> rows;
    bool ok = true;
    if (args.has("--file")) {
        std::vector<Point> points;
        if (!readPointsAuto(args.get("--file"), points) || points.size() < 2) {
            std::fprintf(stderr, "[closestpair] 点文件读取失败或点数不足\n");
            return 1;
        }
        ok = runOne(points.size(), distribution, range, seed, 0.0, algos,
                    bruteLimit, trials, quiet, verify, rows, csv, "", "", &points);
    } else if (args.has("--sweep")) {
        for (long value : parseIntList(args.get("--sweep"))) {
            if (value < 2) continue;
            ok = runOne(static_cast<std::size_t>(value), distribution, range,
                        seed, knownGap, algos, bruteLimit, trials, quiet,
                        verify, rows, csv, saveText, saveBin) && ok;
            saveText.clear();
            saveBin.clear();
        }
    } else {
        const long value = args.getInt("--gen", args.getInt("--n", 1000));
        if (value < 2) return 1;
        ok = runOne(static_cast<std::size_t>(value), distribution, range,
                    seed, knownGap, algos, bruteLimit, trials, quiet, verify,
                    rows, csv, saveText, saveBin);
    }

    if (csv) std::fclose(csv);
    return ok ? 0 : 1;
}
