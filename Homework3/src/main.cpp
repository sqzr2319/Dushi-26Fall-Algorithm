#include "sort_algorithms.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

using Value = std::uint32_t;
using SortFunction = void (*)(std::vector<Value>&);
using Clock = std::chrono::steady_clock;

struct Algorithm {
    const char* name;
    SortFunction sort;
    std::uint64_t max_n;
    bool needs_buffer;
};

const std::vector<Algorithm>& algorithms() {
    static const std::vector<Algorithm> all = {
        {"insertion", sorting::insertion_sort, 100000, false},
        {"shell", sorting::shell_sort, 10000000, false},
        {"quick", sorting::quick_sort, 100000000, false},
        {"merge", sorting::merge_sort, 100000000, true},
        {"radix", sorting::radix_sort, 100000000, true},
    };
    return all;
}

struct Options {
    std::vector<std::uint64_t> sizes = {
        10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000};
    std::vector<std::string> selected = {
        "insertion", "shell", "quick", "merge", "radix"};
    unsigned repeats = 3;
    std::uint32_t seed = 20260929;
    std::filesystem::path csv = "experiments/data/sorting.csv";
    bool selftest = false;
};

std::vector<std::string> split(const std::string& text, char delimiter) {
    std::vector<std::string> result;
    std::stringstream stream(text);
    std::string item;
    while (std::getline(stream, item, delimiter)) {
        if (!item.empty()) {
            result.push_back(item);
        }
    }
    return result;
}

std::uint64_t parse_u64(const std::string& value) {
    std::size_t consumed = 0;
    const std::uint64_t parsed = std::stoull(value, &consumed);
    if (consumed != value.size()) {
        throw std::invalid_argument("invalid integer: " + value);
    }
    return parsed;
}

Options parse_options(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--selftest") {
            options.selftest = true;
        } else if (arg == "--sweep") {
            // The default operation already sweeps the selected sizes.
        } else if (arg == "--sizes" && i + 1 < argc) {
            options.sizes.clear();
            for (const auto& token : split(argv[++i], ',')) {
                options.sizes.push_back(parse_u64(token));
            }
        } else if (arg == "--algorithms" && i + 1 < argc) {
            options.selected = split(argv[++i], ',');
        } else if (arg == "--repeats" && i + 1 < argc) {
            const auto repeats = parse_u64(argv[++i]);
            if (repeats == 0 || repeats > 1000) {
                throw std::invalid_argument("--repeats must be in [1, 1000]");
            }
            options.repeats = static_cast<unsigned>(repeats);
        } else if (arg == "--seed" && i + 1 < argc) {
            const auto seed = parse_u64(argv[++i]);
            if (seed > std::numeric_limits<std::uint32_t>::max()) {
                throw std::invalid_argument("--seed must fit in 32 bits");
            }
            options.seed = static_cast<std::uint32_t>(seed);
        } else if (arg == "--csv" && i + 1 < argc) {
            options.csv = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout
                << "Usage: sort_bench.exe [--sweep] [--sizes n,...] "
                   "[--algorithms insertion,shell,quick,merge,radix] "
                   "[--repeats k] [--seed s] [--csv path] [--selftest]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("unknown or incomplete option: " + arg);
        }
    }

    for (const auto& name : options.selected) {
        const auto found = std::find_if(
            algorithms().begin(), algorithms().end(),
            [&](const Algorithm& algorithm) { return name == algorithm.name; });
        if (found == algorithms().end()) {
            throw std::invalid_argument("unknown algorithm: " + name);
        }
    }
    for (const auto size : options.sizes) {
        if (size == 0) {
            throw std::invalid_argument("input sizes must be positive");
        }
        if (size > std::numeric_limits<std::size_t>::max()) {
            throw std::invalid_argument("input size exceeds this build's address space");
        }
    }
    return options;
}

std::uint64_t available_memory_bytes() {
#ifdef _WIN32
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        return status.ullAvailPhys;
    }
#endif
    return std::numeric_limits<std::uint64_t>::max();
}

std::uint64_t required_memory_bytes(std::uint64_t n, bool needs_buffer,
                                    bool needs_reference) {
    const std::uint64_t arrays = 1 + 1 + (needs_buffer ? 1 : 0) +
                                 (needs_reference ? 1 : 0);
    if (n > std::numeric_limits<std::uint64_t>::max() / (arrays * sizeof(Value))) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return n * arrays * sizeof(Value);
}

std::uint64_t mix64(std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}

struct Fingerprint {
    std::uint64_t sum = 0;
    std::uint64_t mixed_xor = 0;
};

Fingerprint fingerprint(const std::vector<Value>& values) {
    Fingerprint result;
    for (Value value : values) {
        result.sum += value;
        result.mixed_xor ^= mix64(value);
    }
    return result;
}

std::vector<Value> generate_input(std::size_t n, std::uint32_t seed) {
    std::mt19937 engine(seed);
    std::vector<Value> values(n);
    for (auto& value : values) {
        value = engine();
    }
    return values;
}

bool verify_result(const std::vector<Value>& values, const Fingerprint& original,
                   const std::vector<Value>* reference) {
    if (!std::is_sorted(values.begin(), values.end())) {
        return false;
    }
    if (reference != nullptr) {
        return values == *reference;
    }
    const Fingerprint result = fingerprint(values);
    return result.sum == original.sum && result.mixed_xor == original.mixed_xor;
}

void write_row(std::ofstream& output, const std::string& algorithm,
               std::uint64_t n, unsigned trial, unsigned batch_count,
               const std::string& status, const std::string& time_ms,
               const std::string& verified,
               std::uint32_t seed, const std::string& reason) {
    output << algorithm << ',' << n << ',' << trial << ',' << batch_count << ','
           << status << ','
           << time_ms << ',' << verified << ',' << seed << ',' << reason << '\n';
    output.flush();
}

bool selftest() {
    const std::vector<std::vector<Value>> cases = {
        {},
        {0},
        {std::numeric_limits<Value>::max(), 0, 1,
         std::numeric_limits<Value>::max(), 0x80000000u},
        {9, 8, 7, 6, 5, 4, 3, 2, 1, 0},
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
        std::vector<Value>(257, 42),
        {5, 1, 5, 0, 5, 1, 0, 0xffffffffu, 0x80000000u},
    };

    for (const auto& algorithm : algorithms()) {
        for (const auto& input : cases) {
            auto actual = input;
            auto expected = input;
            algorithm.sort(actual);
            std::sort(expected.begin(), expected.end());
            if (actual != expected) {
                std::cerr << "SELFTEST FAILED: " << algorithm.name << '\n';
                return false;
            }
        }
    }
    std::cout << "SELFTEST PASSED: 5 algorithms, " << cases.size()
              << " edge-case inputs each\n";
    return true;
}

int run_sweep(const Options& options) {
    const auto parent = options.csv.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
    const bool needs_header =
        !std::filesystem::exists(options.csv) ||
        std::filesystem::file_size(options.csv) == 0;
    std::ofstream output(options.csv, std::ios::app);
    if (!output) {
        throw std::runtime_error("cannot open CSV output: " + options.csv.string());
    }
    if (needs_header) {
        output << "algorithm,n,trial,batch_count,status,time_ms,verified,seed,reason\n";
    }

    bool all_verified = true;
    for (const std::uint64_t n64 : options.sizes) {
        for (const auto& name : options.selected) {
            const auto& algorithm = *std::find_if(
                algorithms().begin(), algorithms().end(),
                [&](const Algorithm& item) { return name == item.name; });
            if (n64 > algorithm.max_n) {
                const std::string reason = "practical_limit";
                write_row(output, name, n64, 0, 0, "skipped_limit", "", "", options.seed,
                          reason);
                std::cout << name << " n=" << n64 << " skipped (practical limit "
                          << algorithm.max_n << ")\n";
            }
        }

        bool any_eligible = false;
        for (const auto& name : options.selected) {
            const auto& algorithm = *std::find_if(
                algorithms().begin(), algorithms().end(),
                [&](const Algorithm& item) { return name == item.name; });
            if (n64 <= algorithm.max_n) {
                any_eligible = true;
                break;
            }
        }
        if (!any_eligible) {
            continue;
        }

        const auto n = static_cast<std::size_t>(n64);
        std::vector<Value> input;
        try {
            input = generate_input(n, options.seed);
        } catch (const std::bad_alloc&) {
            for (const auto& name : options.selected) {
                const auto& algorithm = *std::find_if(
                    algorithms().begin(), algorithms().end(),
                    [&](const Algorithm& item) { return name == item.name; });
                if (n64 <= algorithm.max_n) {
                    write_row(output, name, n64, 0, 0, "skipped_memory", "", "",
                              options.seed, "input_allocation_failed");
                }
            }
            continue;
        }

        const Fingerprint original = fingerprint(input);
        std::vector<Value> reference;
        const bool exact_check = n <= 1000000;
        if (exact_check) {
            reference = input;
            std::sort(reference.begin(), reference.end());
        }

        for (const auto& name : options.selected) {
            const auto& algorithm = *std::find_if(
                algorithms().begin(), algorithms().end(),
                [&](const Algorithm& item) { return name == item.name; });
            if (n64 > algorithm.max_n) {
                continue;
            }

            const std::uint64_t required = required_memory_bytes(
                n64, algorithm.needs_buffer, exact_check);
            const std::uint64_t available = available_memory_bytes();
            if (required > available - available / 4) {
                write_row(output, name, n64, 0, 0, "skipped_memory", "", "",
                          options.seed, "insufficient_free_physical_memory");
                std::cout << name << " n=" << n64 << " skipped (memory estimate "
                          << (required / (1024 * 1024)) << " MiB)\n";
                continue;
            }

            for (unsigned trial = 1; trial <= options.repeats; ++trial) {
                try {
                    const unsigned batch_count =
                        n <= 1000 ? static_cast<unsigned>(100000 / n) : 1;
                    std::vector<std::vector<Value>> work_batch;
                    work_batch.reserve(batch_count);
                    for (unsigned i = 0; i < batch_count; ++i) {
                        work_batch.push_back(input);
                    }

                    const auto start = Clock::now();
                    for (auto& work : work_batch) {
                        algorithm.sort(work);
                    }
                    const auto finish = Clock::now();
                    const double milliseconds =
                        std::chrono::duration<double, std::milli>(finish - start).count() /
                        batch_count;

                    bool verified = true;
                    for (const auto& work : work_batch) {
                        verified = verify_result(
                            work, original, exact_check ? &reference : nullptr) && verified;
                    }
                    std::ostringstream time_text;
                    time_text << std::fixed << std::setprecision(6) << milliseconds;
                    write_row(output, name, n64, trial, batch_count,
                              verified ? "ok" : "failed", time_text.str(),
                              verified ? "true" : "false", options.seed, "");
                    std::cout << name << " n=" << n64 << " trial=" << trial
                              << " batch=" << batch_count
                              << " time_ms=" << time_text.str()
                              << " verified=" << (verified ? "true" : "false") << '\n';
                    all_verified = all_verified && verified;
                } catch (const std::bad_alloc&) {
                    write_row(output, name, n64, trial, 0, "skipped_memory", "", "",
                              options.seed, "working_allocation_failed");
                    std::cout << name << " n=" << n64
                              << " skipped (working allocation failed)\n";
                    break;
                }
            }
        }
    }

    std::cout << "CSV: " << options.csv.string() << '\n';
    return all_verified ? 0 : 2;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse_options(argc, argv);
        if (options.selftest) {
            return selftest() ? 0 : 1;
        }
        return run_sweep(options);
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
