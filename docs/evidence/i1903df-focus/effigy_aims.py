#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Who turns to a Starvation Effigy while its Spirit of Hunger lives, over the stored logs of a level range.

effigy_aims.py MPLUS_COMPARE_DIR MIN_LEVEL MAX_LEVEL
"""
import glob
import importlib.machinery
import importlib.util
import json
import sys
from collections import Counter, defaultdict

SPIRIT, EFFIGY = 245855, 245567
sys.path.insert(0, sys.argv[1])
loader = importlib.machinery.SourceFileLoader("mpc", sys.argv[1] + "/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader)
MC = importlib.util.module_from_spec(spec)
sys.modules["mpc"] = MC
loader.exec_module(MC)
cache = MC.WclCache("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
per = defaultdict(lambda: [0, 0, 0, 0])     # (14 creatures and more, spec) -> casts while an Effigy and the Spirit live, on the Effigy, on the Spirit, Effigies
turned, tanks, lives, logs = Counter(), Counter(), [], 0
big = Counter()
for path in sorted(glob.glob(str(MC.MPLUS_STORE) + "/den-of-nalorakk/*.json")):
    try:
        rec = json.load(open(path))
        level, run = rec.get("mythic_level"), rec.get("keystone_run_id") or rec.get("run_id")
        if not level or not int(sys.argv[2]) <= level <= int(sys.argv[3]):
            continue
        ref = MC.resolve_ref(str(run), cache)
        side = MC.align.ref_side(ref, 0, 330)
    except Exception as error:  # noqa: BLE001
        print("skip", path.rsplit("/", 1)[1], str(error)[:90])
        continue
    lived, role = {}, MC.wcllib.spec_role
    for t, m, s, amount, entry, key in side["hits"]:
        a = lived.setdefault(key, [entry, t, t, Counter()])
        a[1], a[2] = min(a[1], t), max(a[2], t)
        a[3][m] += amount
    spirits = [v for v in lived.values() if v[0] == SPIRIT]
    found = 0
    for e, a, b, by in lived.values():
        host = next((s for s in spirits if s[1] <= a <= s[2]), None)
        if e != EFFIGY or not host or sum(by.values()) < 3e6 * 0.3 or sum(1 for x in lived.values() if x[1] <= a <= x[2]) < 4:
            continue
        end = min(b, host[2])
        if end - a < 2:
            continue
        found += 1
        lives.append(b - a)
        around = sum(1 for x in lived.values() if x[1] <= a <= x[2])
        n = 0
        for m, sp in side["members"].items():
            mine = [c for c in side["casts"] if c[1] == m and c[3] and a <= c[0] <= end]
            on = sum(c[3] == EFFIGY for c in mine)
            row = per[(around >= 14, sp)]
            row[0] += len(mine)
            row[1] += on
            row[2] += sum(c[3] == SPIRIT for c in mine)
            row[3] += 1
            if role(sp) == "dps" and on >= 2:
                n += 1
            if role(sp) == "tank":
                tanks[on >= 1] += 1
        turned[n] += 1
        big[(around >= 14, n)] += 1
    logs += 1
    print(f"+{level} {run} {ref.label}: {found} Effigies")
print("logs", logs, "Effigies", len(lives), "median life", sorted(lives)[len(lives) // 2])
print("damage dealers with two casts and more at one Effigy:", dict(turned), "tank strikes it:", dict(tanks))
print("(14 creatures and more, dealers):", dict(sorted(big.items())))
for (crowd, sp), (n, on, sp_, k) in sorted(per.items(), key=lambda x: (x[0][0], -x[1][1] / max(1, x[1][0]))):
    print(f"{'14 and more' if crowd else 'fewer':12s}{sp:24s} casts {n:4d} on the Effigy {on / max(1, n):.0%} on the Spirit {sp_ / max(1, n):.0%} over {k} Effigies")
