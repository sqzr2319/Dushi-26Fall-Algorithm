# Homework 2

本目录提交 Homework 2 的两道题：

- 题 1：比较三种矩阵乘法：朴素三重循环、普通分治、Strassen 分治。
- 题 2：最近点对的暴力算法与 \(\Theta(n\lg n)\) 分治算法。

## 目录

~~~text
src/
  matrix/
    matrix.hpp
    matrix.cpp
    main_bench.cpp
  closestpair/
    closestpair.hpp
    closestpair.cpp
    main_closestpair.cpp
bin/
  matrix_bench.exe
  closestpair.exe
report/
  report.tex
  report.pdf
  figures/
    make_figures.py
    matrix_runtime.pdf
    closestpair_runtime.pdf
    closestpair_growth.pdf
experiments/
  run_matmul.ps1
  run_cp.ps1
  cp_selftest.cpp
  data/
    matmul_main.csv
    cp_small.csv
    cp_sweep.csv
CMakeLists.txt
Makefile
实验报告.pdf
~~~

## 编译

~~~bat
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
~~~

或：

~~~bat
mingw32-make
~~~

## 运行

矩阵乘法：

~~~bat
bin\matrix_bench.exe --selftest
bin\matrix_bench.exe --sweep 64,128,256,512,1024 --algo naive,divide-conquer,strassen --base 32 --repeats 3 --csv experiments\data\matmul.csv
~~~

最近点对：

~~~bat
bin\closestpair.exe --gen 1000 --algo dc,brute --verify
bin\closestpair.exe --sweep 1000,5000,10000,20000 --algo dc,brute --trials 3 --csv experiments\data\cp.csv
bin\closestpair.exe --gen 10000000 --algo dc
bin\closestpair.exe --file points.txt --algo dc
~~~

点文件支持文本格式和程序生成的二进制格式。文本文件可先写点数，随后每行一个 x y；也可直接逐行写点坐标。

## 实验

~~~powershell
powershell -ExecutionPolicy Bypass -File experiments\run_matmul.ps1
powershell -ExecutionPolicy Bypass -File experiments\run_cp.ps1
g++ -std=c++17 -O2 -Isrc experiments\cp_selftest.cpp src\closestpair\closestpair.cpp -o bin\cp_selftest.exe
bin\cp_selftest.exe
~~~

实验报告见 report/report.pdf 和根目录的 实验报告.pdf。

需要重新生成报告图表时，在作业目录运行 `python report\figures\make_figures.py`，需安装 Python 3 和 ReportLab。图表数据来自 `experiments\data\` 中的 CSV；重新运行实验脚本会覆盖对应 CSV，计时数值会随机器负载变化。
