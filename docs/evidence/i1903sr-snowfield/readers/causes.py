"""causes.py FIELD_DIR: per key of ours the snow field's stretches: the gather to its last death, the gap, the three Frostfangs, the rest to the ridge."""
import re, statistics, sys
from pathlib import Path
rows = []
for f in sorted(Path(sys.argv[1]).glob("sg*.txt")):
    part = f.read_text().split("== snow field")[1]
    total = int(re.search(r", (\d+) s\n", part)[1])
    c = [(float(a), None if b == "-" else float(b), e) for a, b, e in re.findall(r"^  \+ *(-?[\d.]+) dies +(\S+) +[\d.]+ M entry (\d+)", part, re.M)]
    late = [x for x in c if x[2] == "241874" and x[0] > 150][:3]
    begin = min(x[0] for x in late)
    end = max(x[1] or 0 for x in late)
    big = max(x[1] for x in c if x[1] and x[0] < 150)
    rows.append((big, begin - min(big, begin), end - begin, total - end))
    print(f"{f.stem:8} gather dead +{big:.0f}  gap {rows[-1][1]:.0f}  three Frostfangs {end - begin:.0f}  to the ridge {total - end:.0f}  = {total}")
print("median ", " ".join(f"{statistics.median(r[i] for r in rows):.0f}" for i in range(4)))
