#pragma once

#include <cstdint>
#include <vector>

namespace sorting {

void insertion_sort(std::vector<std::uint32_t>& values);
void shell_sort(std::vector<std::uint32_t>& values);
void quick_sort(std::vector<std::uint32_t>& values);
void merge_sort(std::vector<std::uint32_t>& values);
void radix_sort(std::vector<std::uint32_t>& values);

}  // namespace sorting
