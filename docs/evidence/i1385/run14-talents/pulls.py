#!/usr/bin/env python3
"""Per-pull table from the committed encounter reports: duration, then each damage dealer's spec vs_ref and active%."""
import re, sys
from collections import defaultdict
from pathlib import Path
HERE = Path(__file__).resolve().parent
files = sorted(HERE.glob("attempt*-encounter-*.txt"), key=lambda p: int(re.search(r"encounter-(\d+)", p.name).group(1)))
rows = defaultdict(dict); heads = []
for f in files:
    lines = f.read_text().splitlines()
    m = re.match(r"encounter (\d+): (.+?) \(\d+\), .*?, (kill|wipe), [\d:]+ \(([\d.]+) s\)", lines[0])
    heads.append("%s #%s %s %ss" % (m.group(2).replace("The Coiled Altar", "Altar"), m.group(1), m.group(3), m.group(4)))
    for line in lines[4:40]:
        p = line.split()
        if len(p) > 13 and p[4] == "bot" and p[2] in ("dps", "tank"):
            rows[p[1]].setdefault(heads[-1], []).append("%s/%s%%" % (p[12], p[8]))
out = ["| spec | " + " | ".join(heads) + " |", "|---|" + "---|" * len(heads)]
for spec in sorted(rows):
    out.append("| %s | %s |" % (spec, " | ".join(" ".join(rows[spec].get(h, ["-"])) for h in heads)))
print("vs_ref/active% per bot of the spec\n")
print("\n".join(out))
