#!/usr/bin/env python3
"""One row per wave: the tank's projection at the stand (0-30 s) against its health 2.5 s later (rows with the tank at 90%
or more: median projected / later; pooled loss / health removed at 90%+ and over all rows), the Restoration Shaman's
direct heals tank/dps/self, tank picks at 90%+, self-heal, Healing Tide / Spirit Link median seconds after the stand,
tank and healer alive at +30 s. Reuses tank_diag.py, heal_targets.py, healer_cd.py, survival_cg.py output.

Usage: summary.py DB RUN:SUFFIX,SUFFIX,... [...]"""
import re, statistics, subprocess, sys
here = __file__.rsplit("/", 1)[0]
db = sys.argv[1]
print("wave run | tank 90%+: rows, median projected / later, loss/removed | all rows loss/removed | direct heals tank/dps/self | "
      "tank picks (90%+) | self-heal k/s | Healing Tide / Spirit Link median s after stand (casts) | tank, healer alive +30 s")
for arg in sys.argv[2:]:
    run, sufs = arg.split(":"); sufs = sufs.split(",")
    run_py = lambda s, *a: subprocess.run(["python3", f"{here}/{s}", db, run, *a], capture_output=True, text=True).stdout
    td = run_py("tank_diag.py", *sufs).splitlines()
    hi = next(l for l in td if l.startswith(">=90 |")).split(" | "); al = next(l for l in td if l.startswith("all |")).split(" | ")
    ht = run_py("heal_targets.py", *sufs)
    m = re.search(r"\{(.*)\} \| heal picks on tank (\d+) at >=90% (\d+) \| healer self-heal k/s while alive (\d+)", ht)
    tg = dict(re.findall(r"'(\w+)': (\d+)", m.group(1)))
    cd = run_py("healer_cd.py", *sufs)
    htt = [float(x) for x in re.findall(r"Healing Tide Totem ([+-][\d.]+)", cd)]
    slt = [float(x) for x in re.findall(r"Spirit Link Totem ([+-][\d.]+)", cd)]
    sv = run_py("survival_cg.py", *sufs).splitlines()[-1]
    al_t = re.search(r"tank alive at \+30 s (\d+/\d+), healer alive at \+30 s (\d+/\d+)", sv)
    med = lambda v: f"{statistics.median(v):+.1f}" if v else "-"
    print(f"{run} | {hi[1]}, {hi[3]} / {hi[4]}, {hi[-1]} | {al[-1]} | {tg.get('tank', 0)}/{tg.get('dps', 0)}/{tg.get('self', 0)} | "
          f"{m.group(2)} ({m.group(3)}) | {m.group(4)} | {med(htt)} ({len(htt)}) / {med(slt)} ({len(slt)}) | {al_t.group(1)}, {al_t.group(2)}")
