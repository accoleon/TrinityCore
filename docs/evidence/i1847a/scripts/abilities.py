#!/usr/bin/env python3
"""Damage taken per boss ability against the reference kill (telemetry encounter N --ref --json: ours k/s / reference k/s),
per pull and the median per set. Usage: abilities.py <label>=<encounter-N-ref.json>[,<...>] ..."""
import json, sys, statistics as st, collections
sets = []
for arg in sys.argv[1:]:
    label, files = arg.split("=", 1)
    rows = collections.defaultdict(list); kills = []; deaths = []
    for f in files.split(","):
        d = json.load(open(f))
        kills.append(d["encounter"]["duration_s"])
        deaths.append(sum(p.get("deaths", 0) for p in d["taken"]))
        for r in d["ref"]["damage_taken"]:
            if r["spell"]:
                rows[(r["spell"], r["ability"])].append(r["vs_ref"] if r["ref_ks"] else r["ks"])
    sets.append((label, rows, kills, deaths))
keys = sorted({k for _, rows, _, _ in sets for k in rows}, key=lambda k: k[1])
print("ability".ljust(34) + "".join(f"{l:>26}" for l, _, _, _ in sets))
for k in keys:
    line = f"{k[0]:>8} {k[1][:24]:24}"
    for _, rows, _, _ in sets:
        v = rows.get(k, [])
        line += f"{(f'{st.median(v):.2f} ({min(v):.2f}-{max(v):.2f})' if v else '-'):>26}"
    print(line)
print("(ratio = ours k/s / reference k/s; Submerge and Noxious Slick are 'ours only' rows: their value is ours k/s)")
for l, _, kills, deaths in sets:
    print(f"{l}: kills {', '.join(f'{k:.1f}' for k in kills)} s (median {st.median(kills):.1f}); deaths {deaths} (total {sum(deaths)})")
