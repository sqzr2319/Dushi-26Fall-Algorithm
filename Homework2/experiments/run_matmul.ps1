# Matrix multiplication experiments for the three lecture algorithms.
$ErrorActionPreference = 'Stop'
$HomeworkRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $HomeworkRoot
$B = Join-Path $HomeworkRoot 'bin\matrix_bench.exe'
$D = Join-Path $HomeworkRoot 'experiments\data'
$Csv = Join-Path $D 'matmul_main.csv'
$Log = Join-Path $D 'matmul_main.txt'

& $B --sweep '32,64,96,128,192,256,320,384,512,640' --algo 'naive,divide-conquer,strassen' --base 32 --repeats 3 --seed 20260928 --csv $Csv *> $Log
if ($LASTEXITCODE -ne 0) {
    throw "矩阵实验失败，退出码：$LASTEXITCODE。详见 $Log"
}
