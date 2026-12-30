// =============================================================================
//  common.hpp  --  Homework 2 公共工具
//  算法分析与设计基础 (2026 秋)  Homework 2
//
//  提供：高精度计时、随机数、内存/机器信息查询、命令行解析工具。
//  本文件只包含头文件实现，避免额外的链接依赖。
// =============================================================================
#ifndef HOMEWORK2_COMMON_HPP
#define HOMEWORK2_COMMON_HPP

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace hw2 {

// -----------------------------------------------------------------------------
// 计时
// -----------------------------------------------------------------------------
using Clock = std::chrono::steady_clock;

inline double nowSeconds() {
    return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

// 计时器：一次运行取多次重复中的最小值（最不易受系统噪声干扰的稳健估计）
class Stopwatch {
public:
    void start() { t0_ = Clock::now(); }
    void stop() { t1_ = Clock::now(); }
    double seconds() const {
        return std::chrono::duration<double>(t1_ - t0_).count();
    }
    void reset() { best_ = 1e300; }
    void accumulate() {
        double s = seconds();
        if (s < best_) best_ = s;
    }
    double best() const { return best_; }

private:
    Clock::time_point t0_{}, t1_{};
    double best_ = 1e300;
};

// -----------------------------------------------------------------------------
// 进程峰值内存 (Windows: PeakWorkingSetSize, 单位字节)
// -----------------------------------------------------------------------------
inline std::size_t peakMemoryBytes() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<std::size_t>(pmc.PeakWorkingSetSize);
    }
    return 0;
#else
    return 0;
#endif
}

// 当前可用物理内存 (字节)，用于在申请大内存前做保护性判断
inline std::size_t availableMemoryBytes() {
#if defined(_WIN32)
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) return static_cast<std::size_t>(ms.ullAvailPhys);
    return 0;
#else
    return 0;
#endif
}

// -----------------------------------------------------------------------------
// 确定性伪随机数发生器 (xoshiro256**)：可复现的测试数据
// -----------------------------------------------------------------------------
class Rng {
public:
    explicit Rng(std::uint64_t seed = 0x9E3779B97F4A7C15ull) { seed_(seed); }

    void seed_(std::uint64_t s) {
        // splitmix64 展开种子
        for (int i = 0; i < 4; ++i) {
            s += 0x9E3779B97F4A7C15ull;
            std::uint64_t z = s;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            state_[i] = z ^ (z >> 31);
        }
    }

    std::uint64_t nextU64() {
        const std::uint64_t result = rotl(state_[1] * 5, 7) * 9;
        const std::uint64_t t = state_[1] << 17;
        state_[2] ^= state_[0];
        state_[3] ^= state_[1];
        state_[1] ^= state_[2];
        state_[0] ^= state_[3];
        state_[2] ^= t;
        state_[3] = rotl(state_[3], 45);
        return result;
    }

    // 均匀分布于 [0, 1)
    double nextDouble() {
        return static_cast<double>(nextU64() >> 11) * (1.0 / 9007199254740992.0);
    }

    // 均匀分布于 [lo, hi)
    double uniform(double lo, double hi) { return lo + (hi - lo) * nextDouble(); }

private:
    static std::uint64_t rotl(std::uint64_t x, int k) {
        return (x << k) | (x >> (64 - k));
    }
    std::uint64_t state_[4]{};
};

// -----------------------------------------------------------------------------
// 字符串辅助
// -----------------------------------------------------------------------------
inline std::string humanBytes(double b) {
    const char* unit[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    int i = 0;
    while (b >= 1024.0 && i < 4) { b /= 1024.0; ++i; }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2f %s", b, unit[i]);
    return std::string(buf);
}

inline std::string humanCount(double v) {
    const char* unit[] = {"", "K", "M", "G", "T"};
    int i = 0;
    while (v >= 1000.0 && i < 4) { v /= 1000.0; ++i; }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2f%s", v, unit[i]);
    return std::string(buf);
}

// 简易命令行解析：--key value / --flag
class Args {
public:
    Args(int argc, char** argv) {
        for (int i = 1; i < argc; ++i) items_.push_back(argv[i]);
    }
    bool has(const std::string& key) const {
        for (auto& s : items_)
            if (s == key) return true;
        return false;
    }
    std::string get(const std::string& key, const std::string& def = "") const {
        for (std::size_t i = 0; i + 1 < items_.size(); ++i)
            if (items_[i] == key) return items_[i + 1];
        return def;
    }
    long getInt(const std::string& key, long def) const {
        std::string v = get(key, "");
        if (v.empty()) return def;
        return std::strtol(v.c_str(), nullptr, 10);
    }
    double getDouble(const std::string& key, double def) const {
        std::string v = get(key, "");
        if (v.empty()) return def;
        return std::strtod(v.c_str(), nullptr);
    }
    // 位置参数（不以 '-' 开头且不是某个 --key 的值）
    std::vector<std::string> positional() const {
        std::vector<std::string> out;
        for (std::size_t i = 0; i < items_.size(); ++i) {
            const std::string& s = items_[i];
            if (!s.empty() && s[0] == '-') {
                if (i + 1 < items_.size() && (items_[i + 1].empty() || items_[i + 1][0] != '-'))
                    ++i;  // 跳过该选项的值
                continue;
            }
            out.push_back(s);
        }
        return out;
    }

private:
    std::vector<std::string> items_;
};

// 把字符串按 , ; 空格 切分成若干子串
inline std::vector<std::string> splitList(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == ',' || c == ' ' || c == ';' || c == '\t') {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// 逗号 / 空格分隔的整数列表： "512,1024, 2048"
inline std::vector<long> parseIntList(const std::string& s) {
    std::vector<long> out;
    for (const std::string& t : splitList(s)) out.push_back(std::strtol(t.c_str(), nullptr, 10));
    return out;
}

// 逗号 / 空格分隔的字符串列表： "naive-ikj, blocked,strassen"
inline std::vector<std::string> parseIntListString(const std::string& s) { return splitList(s); }

}  // namespace hw2

#endif  // HOMEWORK2_COMMON_HPP
