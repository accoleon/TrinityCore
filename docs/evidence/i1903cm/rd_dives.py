#!/usr/bin/env python3
"""Razor Dive 1238439 applications per party from the first stand: each tick's caster (the last diver), and every stack rise
(a tick larger than the one before by a third or more, or a new caster) read as a dive; per victim role the dives, the
seconds between consecutive dives in the party, and the largest stack reached (tick / the party's single-stack tick).
Usage: rd_dives.py DB RUN WINDOW_S SUFFIX..."""
import collections, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); win = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
BASES = {"Viadok": "tank", "Kukokarn": "healer", "Tretrarreis": "Arms", "Saedragliax": "Outlaw", "Tuflashor": "Feral"}
allgaps, allrole, allmax = [], collections.Counter(), collections.Counter()
for suf in sys.argv[4:]:
    g = {inv.get(b[:12 - len(suf)] + suf): r for b, r in BASES.items()}
    tank = next(k for k, v in g.items() if v == "tank")
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, tank)).fetchone()[0]
    if not st:
        continue
    dives = []
    peak = {}
    for guid, role in g.items():
        ticks = db.execute("SELECT t, json_extract(payload,'$.source_guid'), json_extract(payload,'$.original') FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND json_extract(payload,'$.spell')=1238439 AND t>=? AND t<=? ORDER BY t", (run, guid, st - 20000, st + win)).fetchall()
        prev = None
        for t, src, amt in ticks:
            if prev is None or t - prev[0] > 1600 or amt > prev[2] * 1.33 or src != prev[1]:
                dives.append(((t - st) / 1000, role, src[-4:]))
            prev = (t, src, amt)
        base = min((a for _, _, a in ticks), default=0)
        peak[role] = round(max((a for _, _, a in ticks), default=0) / base) if base else 0
    dives.sort()
    gaps = [round(b[0] - a[0], 1) for a, b in zip(dives, dives[1:])]
    allgaps += gaps
    for d in dives:
        allrole[d[1]] += 1
    for r, p in peak.items():
        allmax[(r, p)] += 1
    print(f"{suf}: dives " + " ".join(f"{t:+.1f}>{r}({s})" for t, r, s in dives) + f"; peak stacks {peak}")
allgaps.sort()
print(f"pooled: dives by victim {dict(allrole)}; gap between dives median {allgaps[len(allgaps) // 2] if allgaps else 0} s, under 2 s {sum(1 for x in allgaps if x < 2)} of {len(allgaps)}")
