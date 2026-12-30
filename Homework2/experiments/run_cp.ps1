# Closest-pair experiments for the lecture algorithms.
$ErrorActionPreference = 'Stop'
$HomeworkRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $HomeworkRoot
$B = Join-Path $HomeworkRoot 'bin\closestpair.exe'
$D = Join-Path $HomeworkRoot 'experiments\data'
$SmallCsv = Join-Path $D 'cp_small.csv'
$SmallLog = Join-Path $D 'cp_small.txt'
$SweepCsv = Join-Path $D 'cp_sweep.csv'
$SweepLog = Join-Path $D 'cp_sweep.txt'

& $B --sweep '1000,2000,5000,10000,20000' --dist uniform --algo 'dc,brute' --trials 3 --seed 20260928 --csv $SmallCsv *> $SmallLog
if ($LASTEXITCODE -ne 0) {
    throw "小规模最近点对实验失败，退出码：$LASTEXITCODE。详见 $SmallLog"
}

& $B --sweep '100000,300000,1000000' --dist uniform --algo dc --trials 3 --seed 20260928 --csv $SweepCsv *> $SweepLog
if ($LASTEXITCODE -ne 0) {
    throw "大规模最近点对实验失败，退出码：$LASTEXITCODE。详见 $SweepLog"
}
