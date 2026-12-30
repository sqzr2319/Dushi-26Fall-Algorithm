# Homework 5 图像接缝压缩实验

## 文件

- `src/seam_carve.py`：算法实现与命令行入口
- `bin/seam_carve.exe`：Windows 可执行程序
- `experiments/`：正确性测试、计时程序及结果
- `report/report.tex`：实验报告源码
- `实验报告.pdf`：实验报告

## 运行

Windows PowerShell 示例：

```powershell
bin\seam_carve.exe input.png output.png --width 400 --height 300
```

也可以安装 Python 3、NumPy、Pillow 后运行：

```powershell
python src\seam_carve.py input.png output.png --width 400 --height 300
```

输入支持 Pillow 可读取的常见图像格式，程序将输入转换为 RGB。输出格式由扩展名决定，建议使用 PNG，避免有损压缩改变像素值。目标宽度和高度须在 1 与原图对应尺寸之间。程序按先纵向后横向的顺序删除接缝，输出目标尺寸、接缝数量、总耗时和输出位置。

## 实验复现

```powershell
python experiments\run_experiments.py
python experiments\test_seam.py
```

实验图片由确定性数学图案生成，用于可复现实验。计时数据写入 `experiments/data/timing.csv`。
