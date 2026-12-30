# Homework 3 Sorting Experiment

本目录完成 Homework 3 第 3 题的必做部分：对 32 位无符号整数比较插入排序、Shell 排序、快速排序、归并排序和基数排序。

## 目录

~~~text
src/                         排序实现与实验程序
bin/sort_bench.exe           Windows x64 可执行文件
experiments/
  run_experiments.ps1        运行完整规模表并生成图表
  data/sorting.csv           每次运行的原始计时与状态
  data/summary.csv           各规模、算法的中位数汇总
report/report.tex            实验报告 LaTeX 源文件
report/figures/              报告图表和自动生成的结果表
实验报告.pdf                  实验报告
Makefile
CMakeLists.txt
~~~

## 编译

Windows PowerShell 中可用已安装的 MinGW-w64 GCC：

~~~powershell
g++ -std=c++17 -O2 -Wall -Wextra src\main.cpp src\sort_algorithms.cpp -o bin\sort_bench.exe
~~~

也可用 CMake：

~~~powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
~~~

## 运行

运行正确性自检：

~~~powershell
bin\sort_bench.exe --selftest
~~~

运行作业中的全部输入规模并重新生成原始数据、汇总表和运行时间图：

~~~powershell
powershell -ExecutionPolicy Bypass -File experiments\run_experiments.ps1
~~~

也可手动指定算法、规模、重复次数、随机种子和 CSV：

~~~powershell
bin\sort_bench.exe --sweep --sizes 10,100,1000,10000 --algorithms insertion,shell,quick,merge,radix --repeats 3 --seed 20260929 --csv experiments\data\sorting.csv
~~~

每个规模使用固定种子生成相同的均匀随机输入供各算法排序。计时不包含输入生成、工作数组复制和结果校验；归并排序与基数排序的临时缓冲区分配包含在算法计时内。为避免极短排序低于计时器分辨率，对 n <= 1000 的每次试验计时多份相同数据，再除以排序次数求单次平均值；批次数记录在原始 CSV 中。程序将过大的规模写为 skipped_limit，内存估算不适合当前可用物理内存时写为 skipped_memory。

本次实验的实测上限为：插入排序 10^5、Shell 排序 10^7、快速排序/归并排序/基数排序 10^8。这些上限用于控制二次算法的实验时间，并避免在环境检查记录约 4.4 GiB 可用物理内存时对 10^9 个元素进行高风险的大规模分配；程序仍会为 10^9 输出明确的跳过记录。

## 算法版本

- 插入排序：从左向右将当前键插入已排序前缀。
- Shell 排序：采用原始 Shell 间隔序列 n/2, n/4, ..., 1，每个间隔执行一次 gapped insertion sort。
- 快速排序：采用末元素枢轴。
- 归并排序：稳定合并两个有序子区间。
- 基数排序：每趟用稳定计数排序处理一个低位优先的 8 位数字，共四趟。

正确性自检将五个核心算法分别与 std::sort 的结果做精确比较。正式计时中，n <= 10^6 也与精确排序结果比较；更大规模检查有序性并比较 64 位和与 64 位混合哈希异或指纹。
