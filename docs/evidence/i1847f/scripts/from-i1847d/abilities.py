#!/usr/bin/env python3
"""Damage taken by ability per set, from `telemetry encounter N --ref --json` files: the median (range) of each pull's
vs_ref (ours k/s / reference k/s); for a spell the reference lacks ('ours only'), ours k/s. Kills and deaths per set.
Usage: abilities.py NAME=DIR[:N,N,...][|DIR...] ...  (DIR holds encounter-N-ref.json; without :N every file in DIR)"""
import json, sys, glob, os, re, statistics as st, collections

sets = []
for arg in sys.argv[1:]:
    name, spec = arg.split("=", 1)
    files = []
    for part in spec.split("|"):
        d, _, ns = part.partition(":")
        files += [os.path.join(d, f"encounter-{n}-ref.json") for n in ns.split(",")] if ns else \
            sorted(glob.glob(os.path.join(d, "encounter-*-ref.json")), key=lambda p: int(re.search(r"encounter-(\d+)", p).group(1)))
    sets.append((name, [json.load(open(f)) for f in files]))

rows = collections.OrderedDict()
for name, pulls in sets:
    for p in pulls:
        for r in p["ref"]["damage_taken"]:
            v = r["vs_ref"] if r.get("vs_ref") is not None and r.get("ref_amount") else r["ks"]
            rows.setdefault((int(r["spell"]) if str(r["spell"]).isdigit() else r["spell"], r["ability"]), {}).setdefault(name, []).append(v)
print(f"{'ability':40}" + "".join(f"{n:>24}" for n, _ in sets))
for (sp, ab), per in sorted(rows.items(), key=lambda kv: kv[0][1]):
    cells = []
    for n, pulls in sets:
        v = per.get(n, [])
        cells.append(f"{st.median(v):.2f} ({min(v):.2f}-{max(v):.2f})" if v else "-")
    print(f"{sp:>8} {ab[:30]:31}" + "".join(f"{c:>24}" for c in cells))
print("(ratio = ours k/s / reference k/s; a spell the reference lacks shows ours k/s)")
for n, pulls in sets:
    k = [round(p["encounter"]["duration_s"], 1) for p in pulls]
    dz = [len(p["deaths"]) for p in pulls]
    print(f"{n}: kills {', '.join(map(str, k))} s (median {st.median(k)}); deaths {dz} (total {sum(dz)})")
    for p in pulls:
        for d in p["deaths"]:
            print(f"   encounter {p['encounter']['id']}: {json.dumps(d)[:240]}")
