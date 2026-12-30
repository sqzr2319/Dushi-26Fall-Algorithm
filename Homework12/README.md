# 第十二次作业 · 并行矩阵乘法

## Windows x64 运行

解压后，在含本文件的目录中打开 PowerShell。bin/matrix.exe 已静态链接 GCC 和 OpenMP 运行库，只依赖 Windows 系统 DLL。

```powershell
.\bin\matrix.exe --check
'1 2 3 4 5 6 7 8' | .\bin\matrix.exe 2 4 1 1 --input
.\bin\matrix.exe 32 8 1 7
.\bin\matrix.exe 512 8 64 7
```

- `--check` 执行 560 组测试，预期输出 `560 cases x 4 algorithms passed`。
- 计算格式为 `matrix.exe n P b r [--input]`。n 为矩阵阶数，P 为并行线程数（1 至 64），b 为递归截止阶数，r 为计时轮数（1 至 101）。n、b 均取 1 到 1024 之间的 2 的幂。为限制任务数量，要求 n ≤ 64b。
- 默认生成种子为 2026 的随机方阵。用 `--input` 时按行输入 A 再输入 B，以空白分隔，共 2n² 个整数，范围为 −9 至 9，末尾另打印乘积。示例的两行结果应为 `19 22`、`43 50`。
- b=1 逐层递归到标量，适合小规模对照。b>1 时，阶数不超过 b 的子矩阵按串行 i,j,k 三重循环计算。每个并行版本在一个 OpenMP 线程组内运行。建议大规模使用 b=64。
- CSV 列依次为阶数、指定并行线程数、截止阶数、轮次、算法名、耗时（毫秒）。serial 始终串行，loop 为循环并行，recursive 为带 D 的分治并行，two_phase 为第 1 题的两轮法。所有算法先预热一次，每次与 64 位参考结果逐项核对，出错时返回非零状态。

## 重新编译与测量

使用 MinGW-w64 GCC 14.2.0（w64devkit，OpenMP 4.5）。可直接编译，或用 CMake 生成独立构建目录。

```powershell
g++ -std=c++17 -O3 -Wall -Wextra -pedantic -static -fopenmp -s src/main.cpp -o bin/matrix.exe

cmake -S src -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

用 Python 3.13 标准库执行 `python experiments/run.py`，脚本调用 bin/matrix.exe，完成后覆盖 experiments/raw.csv（逐轮记录）和 experiments/results.csv（各组中位数，单位毫秒）。完整测试需要数分钟，其中 1024 阶的单线程对照耗时较长。再次测量会有波动，文稿中的数据与图表保留原始实验值。
