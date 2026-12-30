# Homework 10 第 2 题 · 字符串匹配

Windows 11 x64，PowerShell 在解压目录运行，已有 bin/match.exe，无需额外运行库。

```powershell
.\bin\match.exe .\experiments\sample.txt 'A9!A9!'
.\bin\match.exe .\experiments\sample.txt 'A9!' --all
.\bin\match.exe .\experiments\sample.txt .\experiments\sample.txt --file
```

格式为 match 文本路径 模式 [选项]。默认将第二个参数作为字面串，含空格请加引号。可选一个选项。

- 默认输出三种算法各自的命中数、耗时（毫秒）及共同的前 20 个偏移。上例第一行应得到 0 和 3。
- --all 输出全部偏移，可用 > hits.txt 重定向。
- --file 将第二个参数当作模式文件路径，读取整个文件并输出全部偏移，适合跨行模式。
- --bench 预热一次后取七次中位数。各次结果逐项核对，错误返回非零状态。

偏移从 0 起，包含重叠。按原始字节区分大小写，保留 BOM、空格、回车和换行。建议用 ASCII 文本及英文路径。允许空文本，模式须非空，单个输入上限十亿字节，实际受内存限制。

## 重建及复现

使用 MinGW-w64 GCC 14.2.0，以下命令在项目根目录执行。另提供 src/CMakeLists.txt，可用 cmake -S src -B build 和 cmake --build build --config Release 构建到 build 目录。实验脚本使用 bin 下的程序。

```powershell
g++ -std=c++17 -O2 -Wall -static -s src/main.cpp -o bin/match.exe
g++ -std=c++17 -O2 src/check.cpp -o check.exe
.\check.exe
python experiments/run.py
```

check 穷举二元串，预期 128898 passed。run.py 使用 Python 3.13 标准库创建临时 txt 并覆盖 experiments/results.csv。报告对应随包 CSV，重新测量会有波动。
