#!/usr/bin/env python3
"""fight_table.py AB.txt[,AB2.txt] : with/without numbers of every switched talent, from ab_compare.py --z 0 --spells output."""
import json, re, sys
B, P = json.load(open("batches.json")), json.load(open("fight_proof.json"))
rows = {}
for w, f in enumerate(sys.argv[1].split(","), 1):
    for l in open(f):
        if m := re.match(r"## (\w+) batch (\d)", l): bot, b = m[1], m[2]; continue
        if m := re.match(r"\s+(\w+) (\d+) (.*?)  ?(?=hit|crit|rate|up|critical)(.*)", l): rows[(w, bot, b, m[1], int(m[2]))] = m[4]
n = {"shown": 0, "not shown": 0, "no data": 0}
for b in sorted(B):
    for bot, ids in B[b].items():
        for i in ids:
            if str(i) not in P: print(i, bot, "| no single number"); continue
            k, s, how, want = P[str(i)]; verdict, seen = "no data", []
            for w in range(1, len(sys.argv[1].split(",")) + 1):
                t = rows.get((w, bot, b, k, s))
                if not t: continue
                r = re.search(r"rate ([\d.]+)/([\d.]+)", t); h = re.search(r"\bhit \S+ x([\d.]+)\+-([\d.]+)", t); c = re.search(r"crit \S+ x([\d.]+)\+-([\d.]+)", t)
                ok = None
                if how == "gone" and r and float(r[1]) > 0: ok = float(r[2]) <= .02 * float(r[1])
                elif how == "rate" and r and float(r[1]) + float(r[2]) > 0: ok = float(r[1]) > float(r[2]) if "less" not in want else float(r[1]) < float(r[2])
                elif how == "hit" and (h or c): x = h or c; ok = float(x[1]) - 2 * float(x[2]) > 1
                if ok is not None: verdict = "shown" if ok or verdict == "shown" else "not shown"
                seen.append(f"w{w}: " + "; ".join(p for p in t.split("; ") if p.startswith(("rate", "hit", "crit ", "up"))))
            n[verdict] += 1
            print(i, bot, b, "|", k, s, how, want, "|", verdict, "|", " ".join(seen))
print(n)
