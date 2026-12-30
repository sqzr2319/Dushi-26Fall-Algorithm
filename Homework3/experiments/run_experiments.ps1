$ErrorActionPreference = "Stop"

$project = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $project "bin\sort_bench.exe"
$csv = Join-Path $project "experiments\data\sorting.csv"
$summary = Join-Path $project "experiments\data\summary.csv"

if (-not (Test-Path $exe)) {
    throw "Executable not found. Build sort_bench.exe first."
}

Remove-Item $csv, $summary -Force -ErrorAction SilentlyContinue
& $exe --sweep --sizes "10,100,1000,10000,100000,1000000,10000000,100000000,1000000000" --algorithms "insertion,shell,quick,merge,radix" --repeats 3 --seed 20260929 --csv $csv
if ($LASTEXITCODE -ne 0) {
    throw "The benchmark reported a correctness failure."
}

python (Join-Path $PSScriptRoot "plot_results.py") --csv $csv --project $project
if ($LASTEXITCODE -ne 0) {
    throw "Plot and summary generation failed."
}
