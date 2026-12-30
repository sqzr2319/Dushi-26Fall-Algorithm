// 矩阵乘法实验的命令行程序。
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../common.hpp"
#include "matrix.hpp"

using namespace hw2;

static void printUsage() {
    std::printf(R"(用法: matrix_bench [选项]

  --n <num>            矩阵阶数，默认 512
  --sweep <list>       规模扫描，如 64,128,256,512,1024
  --algo <list>        naive, divide-conquer, strassen
  --base <num>         递归基，默认 32
  --repeats <num>      每个算法重复次数，取最小值，默认 1
  --seed <num>         随机种子，默认 20260928
  --no-check           跳过结果校验
  --csv <file>         输出 CSV
  --selftest           运行多组规模与递归基的正确性测试
  --quiet              只输出 CSV 行
  -h, --help           显示帮助

示例:
  matrix_bench --selftest
  matrix_bench --sweep 64,128,256,512,1024 --repeats 3 --csv data/matmul.csv
  matrix_bench --n 1024 --algo naive,divide-conquer,strassen --base 32
)"); 
}

struct Row {
    std::size_t n = 0;
    MatrixAlgo algo = MatrixAlgo::Naive;
    std::size_t param = 0;
    double seconds = 0.0;
    double gflops = 0.0;
    double maxAbs = 0.0;
    double maxRel = 0.0;
    std::uint64_t mul = 0;
    std::uint64_t add = 0;
    std::size_t peak = 0;
};

static const char* kCsvHeader =
    "n,algo,param,seconds,gflops,mul_ops,add_ops,max_abs_err,max_rel_err,peak_mem_bytes";

static void writeCsvRow(std::FILE* f, const Row& r) {
    std::fprintf(f, "%zu,%s,%zu,%.6f,%.6f,%llu,%llu,%.3e,%.3e,%zu\n",
                 r.n, algoName(r.algo), r.param, r.seconds, r.gflops,
                 static_cast<unsigned long long>(r.mul),
                 static_cast<unsigned long long>(r.add), r.maxAbs, r.maxRel,
                 r.peak);
}

static std::size_t algorithmParam(MatrixAlgo algo, const BenchOptions& opt) {
    return algo == MatrixAlgo::Naive ? 0 : opt.strassenBase;
}

static void runOneSize(std::size_t n, const std::vector<MatrixAlgo>& algos,
                       const BenchOptions& opt, bool check, bool quiet,
                       std::vector<Row>& rows, std::FILE* csv) {
    Matrix A = allocMatrix(n), B = allocMatrix(n), C = allocMatrix(n), Ref = allocMatrix(n);
    if (!A.data || !B.data || !C.data || !Ref.data) {
        std::fprintf(stderr, "[bench] n=%zu 内存分配失败，跳过\n", n);
        freeMatrix(A); freeMatrix(B); freeMatrix(C); freeMatrix(Ref);
        return;
    }
    fillRandom(A, opt.seed);
    fillRandom(B, opt.seed ^ 0x5DEECE66Dull);

    bool haveRef = false;
    if (check) {
        BenchOptions refOpt = opt;
        refOpt.repeats = 1;
        haveRef = runAlgo(MatrixAlgo::Naive, A, B, Ref, refOpt).ok;
    }

    if (!quiet) {
        std::printf("\n=== n = %zu ===\n", n);
        std::printf("  %-16s %8s %12s %12s %12s %12s %12s\n",
                    "算法", "参数", "时间(s)", "GFLOPS*", "乘次数",
                    "加/减次数", "最大相对误差");
    }

    const double flops = 2.0 * static_cast<double>(n) * n * n;
    for (MatrixAlgo algo : algos) {
        BenchResult result = runAlgo(algo, A, B, C, opt);
        if (!result.ok) continue;

        Row row;
        row.n = n;
        row.algo = algo;
        row.param = algorithmParam(algo, opt);
        row.seconds = result.seconds;
        row.gflops = flops / result.seconds / 1e9;
        row.mul = result.ops.mul;
        row.add = result.ops.add;
        row.peak = result.peakBytes;
        if (check && haveRef)
            compareMatrix(Ref, C, row.maxAbs, row.maxRel);
        rows.push_back(row);
        if (csv) writeCsvRow(csv, row);

        if (!quiet) {
            std::printf("  %-16s %8zu %12.4f %12.2f %12s %12s %12.3e\n",
                        algoName(algo), row.param, row.seconds, row.gflops,
                        humanCount(static_cast<double>(row.mul)).c_str(),
                        humanCount(static_cast<double>(row.add)).c_str(),
                        row.maxRel);
        }
    }
    if (!quiet)
        std::printf("  (*) GFLOPS 统一按 2n^3 浮点运算除以实测时间计算\n");

    freeMatrix(A); freeMatrix(B); freeMatrix(C); freeMatrix(Ref);
}

static int selfTest() {
    const std::size_t sizes[] = {1, 2, 3, 4, 5, 7, 8, 11, 16, 17, 31, 32,
                                 33, 64, 65, 100, 128, 129, 200};
    const std::size_t bases[] = {1, 2, 4, 8, 16, 32};
    int failures = 0;

    for (std::size_t n : sizes) {
        Matrix A = allocMatrix(n), B = allocMatrix(n), Ref = allocMatrix(n), C = allocMatrix(n);
        if (!A.data || !B.data || !Ref.data || !C.data) {
            std::fprintf(stderr, "[selftest] n=%zu 分配失败\n", n);
            freeMatrix(A); freeMatrix(B); freeMatrix(Ref); freeMatrix(C);
            return 1;
        }
        fillRandom(A, 12345 + n);
        fillRandom(B, 999 + n);
        BenchOptions opt;
        opt.repeats = 1;
        runAlgo(MatrixAlgo::Naive, A, B, Ref, opt);

        for (std::size_t base : bases) {
            opt.strassenBase = base;
            for (MatrixAlgo algo : allAlgos()) {
                runAlgo(algo, A, B, C, opt);
                double absErr = 0.0, relErr = 0.0;
                compareMatrix(Ref, C, absErr, relErr);
                const double tol = 1e-5 * std::max<std::size_t>(1, n);
                if (relErr > tol) {
                    std::printf("[FAIL] n=%zu base=%zu algo=%s rel=%.3e tol=%.3e\n",
                                n, base, algoName(algo), relErr, tol);
                    ++failures;
                }
            }
        }
        std::printf("[selftest] n=%zu 通过\n", n);
        freeMatrix(A); freeMatrix(B); freeMatrix(Ref); freeMatrix(C);
    }
    std::printf("\n自检%s：%d 个失败用例。\n", failures == 0 ? "通过" : "失败", failures);
    return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
    Args args(argc, argv);
    if (args.has("-h") || args.has("--help")) {
        printUsage();
        return 0;
    }
    if (args.has("--selftest")) return selfTest();

    BenchOptions opt;
    opt.seed = static_cast<std::uint64_t>(args.getInt("--seed", 20260928));
    opt.repeats = std::max(1, static_cast<int>(args.getInt("--repeats", 1)));
    opt.strassenBase = static_cast<std::size_t>(std::max(1L, args.getInt("--base", 32)));
    const bool check = !args.has("--no-check");
    const bool quiet = args.has("--quiet");

    std::vector<MatrixAlgo> algos;
    const std::string algoList = args.get("--algo", "");
    if (algoList.empty()) {
        algos = allAlgos();
    } else {
        for (const std::string& name : splitList(algoList)) {
            MatrixAlgo algo;
            if (parseAlgo(name, algo)) algos.push_back(algo);
            else std::fprintf(stderr, "[bench] 未知算法 '%s'\n", name.c_str());
        }
    }
    if (algos.empty()) return 1;

    std::vector<std::size_t> sizes;
    if (args.has("--sweep")) {
        for (long value : parseIntList(args.get("--sweep")))
            if (value > 0) sizes.push_back(static_cast<std::size_t>(value));
    } else {
        sizes.push_back(static_cast<std::size_t>(std::max(1L, args.getInt("--n", 512))));
    }

    std::FILE* csv = nullptr;
    if (args.has("--csv")) {
        csv = std::fopen(args.get("--csv").c_str(), "wb");
        if (!csv) {
            std::fprintf(stderr, "无法写入 CSV 文件\n");
            return 1;
        }
        std::fprintf(csv, "%s\n", kCsvHeader);
    }

    std::vector<Row> rows;
    for (std::size_t n : sizes)
        runOneSize(n, algos, opt, check, quiet, rows, csv);

    if (csv) std::fclose(csv);
    return 0;
}
