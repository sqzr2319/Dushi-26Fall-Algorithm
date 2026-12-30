#include "sort_algorithms.hpp"

#include <array>
#include <cstddef>
#include <utility>

namespace sorting {
namespace {

using Value = std::uint32_t;
using Index = std::ptrdiff_t;

void quick_sort_range(std::vector<Value>& values, Index low, Index high) {
    while (low < high) {
        const Value pivot = values[static_cast<std::size_t>(high)];
        Index boundary = low;
        for (Index j = low; j < high; ++j) {
            if (values[static_cast<std::size_t>(j)] <= pivot) {
                std::swap(values[static_cast<std::size_t>(boundary)],
                          values[static_cast<std::size_t>(j)]);
                ++boundary;
            }
        }
        std::swap(values[static_cast<std::size_t>(boundary)],
                  values[static_cast<std::size_t>(high)]);

        const Index left_size = boundary - low;
        const Index right_size = high - boundary;
        if (left_size < right_size) {
            quick_sort_range(values, low, boundary - 1);
            low = boundary + 1;
        } else {
            quick_sort_range(values, boundary + 1, high);
            high = boundary - 1;
        }
    }
}

void merge_range(std::vector<Value>& values, std::vector<Value>& buffer,
                 std::size_t low, std::size_t middle, std::size_t high) {
    std::size_t left = low;
    std::size_t right = middle;
    std::size_t out = low;

    while (left < middle && right < high) {
        if (values[left] <= values[right]) {
            buffer[out++] = values[left++];
        } else {
            buffer[out++] = values[right++];
        }
    }
    while (left < middle) {
        buffer[out++] = values[left++];
    }
    while (right < high) {
        buffer[out++] = values[right++];
    }
    for (std::size_t i = low; i < high; ++i) {
        values[i] = buffer[i];
    }
}

void merge_sort_range(std::vector<Value>& values, std::vector<Value>& buffer,
                      std::size_t low, std::size_t high) {
    if (high - low < 2) {
        return;
    }
    const std::size_t middle = low + (high - low) / 2;
    merge_sort_range(values, buffer, low, middle);
    merge_sort_range(values, buffer, middle, high);
    merge_range(values, buffer, low, middle, high);
}

}  // namespace

void insertion_sort(std::vector<Value>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        const Value key = values[i];
        std::size_t j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = key;
    }
}

void shell_sort(std::vector<Value>& values) {
    for (std::size_t gap = values.size() / 2; gap > 0; gap /= 2) {
        for (std::size_t i = gap; i < values.size(); ++i) {
            const Value key = values[i];
            std::size_t j = i;
            while (j >= gap && values[j - gap] > key) {
                values[j] = values[j - gap];
                j -= gap;
            }
            values[j] = key;
        }
    }
}

void quick_sort(std::vector<Value>& values) {
    if (values.size() > 1) {
        quick_sort_range(values, 0, static_cast<Index>(values.size()) - 1);
    }
}

void merge_sort(std::vector<Value>& values) {
    std::vector<Value> buffer(values.size());
    merge_sort_range(values, buffer, 0, values.size());
}

void radix_sort(std::vector<Value>& values) {
    constexpr unsigned kBitsPerDigit = 8;
    constexpr std::size_t kBucketCount = 1u << kBitsPerDigit;
    constexpr Value kDigitMask = static_cast<Value>(kBucketCount - 1);

    std::vector<Value> buffer(values.size());
    for (unsigned shift = 0; shift < 32; shift += kBitsPerDigit) {
        std::array<std::size_t, kBucketCount> ends{};
        for (Value value : values) {
            ++ends[(value >> shift) & kDigitMask];
        }
        for (std::size_t i = 1; i < ends.size(); ++i) {
            ends[i] += ends[i - 1];
        }
        for (std::size_t i = values.size(); i > 0; --i) {
            const Value value = values[i - 1];
            const std::size_t digit = (value >> shift) & kDigitMask;
            buffer[--ends[digit]] = value;
        }
        values.swap(buffer);
    }
}

}  // namespace sorting
