import csv
import random
import string
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
exe = root / "bin/match.exe"
rng = random.Random(2026)
alphabet = string.ascii_letters + string.digits + ".,!?"
base = "".join(rng.choices(alphabet, k=1000000))
assert set(base) == set(alphabet)
with TemporaryDirectory() as folder, (root/"experiments/results.csv").open("w", newline="") as out:
    path = Path(folder)/"input.txt"
    writer = csv.writer(out)
    writer.writerow(["case","n","m","hits","BF_ms","KMP_ms","BM_ms"])
    for kind in ["random","miss","dense"]:
        for n,m in [(125000,32),(250000,32),(500000,32),(1000000,32),
                    (1000000,8),(1000000,16),(1000000,64),(1000000,128)]:
            t,p = base[:n],base[:m]
            if kind != "random":
                t,p = "a"*n,"a"*m
                if kind == "miss":
                    p = p[:-1]+"b"
            path.write_bytes(t.encode())
            lines = subprocess.check_output([exe,path,p,"--bench"],text=True).splitlines()
            count = int(lines[0].split()[1])
            assert count == {"random":1,"miss":0,"dense":n-m+1}[kind]
            writer.writerow([kind,n,m,count]+[line.split()[3] for line in lines[:3]])
