#!/usr/bin/env python3
"""usage: summarize.py <Server-lines.log[.gz]> <label>-pull<N>.json ...

Per Twin Fangs pull (telemetry <slice> encounter N --ref --json): the acceptance lines of item 1712's Caustic Globule run.
Kill time against the band; deaths; the Caustic Globules formed, touched (1289201 contact lines) and ruptured (1290338) in the
pull's instance from the boss script's lines; Caustic Globule contacts against the reference's 26; the damage-taken rows of
Toxic Fumes 1294976, melee 1 and Stone Breaker 1310371 against the reference; the Eternal Venom stack sources (unavoidable
k/s, every avoidable source's per-minute ratio); each contact: who, role, stacks before."""
import gzip
import json
import re
import sys
from collections import Counter

REF_CONTACTS = 26


def fr(v):
    return "-" if v is None else f"{v:.2f}"


log_path, files = sys.argv[1], sys.argv[2:]
opener = gzip.open if log_path.endswith(".gz") else open
lines = list(opener(log_path, "rt", errors="replace"))

for f in files:
    d = json.load(open(f))
    e, r = d["encounter"], d["ref"]
    inst = e["instance_id"]
    role = {p["player"]: f"{p.get('role', '?')} {p.get('spec', '')}" for p in d["damage"]}
    rx = re.compile(r"\[3421 t=([\d.]+)s i%d\] " % inst)
    mine = [l for l in lines if rx.search(l)]
    formed = sum(1 for l in mine if re.search(r"Caustic Globule #\d+ formed", l))
    contacts = [l for l in mine if "casts 1289201 Caustic Globule on" in l and "contact:" in l]
    ruptures = sum(1 for l in mine if "casts 1290338 " in l)
    k = r["kill"]
    print(f"== {f.rsplit('/', 1)[-1][:-5]} (encounter {e['id']}, instance {inst})")
    print(f"kill {k['ours_s']:.1f} s, band {k['band_lo_s']:.1f}-{k['band_hi_s']:.1f}: {k['verdict']}; deaths {sum(p.get('deaths', 0) for p in d['damage'])}")
    print(f"globules formed {formed}, touched {len(contacts)}, ruptured {ruptures}; contacts vs reference {REF_CONTACTS}: "
          f"{len(contacts) / REF_CONTACTS:.2f}")
    rows = {x["spell"]: x for x in r["damage_taken"]}
    for sid in ("1294976", "1", "1310371", "1289201", "1290338"):
        x = rows.get(sid)
        if x:
            vs = x["vs_ref"]
            print(f"  taken {sid:>8} {x['ability']:<16} {x['ks']:7.1f} k/s vs {x['ref_ks']:7.1f}: "
                  f"{'-' if vs is None else f'{vs:.2f}'} {x['flag']}")
    for a in r.get("stack_sources") or []:
        print(f"  {a['tick']} from unavoidable stacks ({', '.join(map(str, a['unavoidable']))}): {a['unavoidable_ks']:.1f} k/s vs "
              f"{a['ref_unavoidable_ks']:.1f}: {fr(a['unavoidable_vs'])} {a['unavoidable_flag']}; every stack {fr(a['total_vs'])} {a['total_flag']}")
        for x in a["rows"]:
            cls = {True: "avoidable", False: "unavoidable"}.get(x["avoidable"], "-")
            print(f"    source {x['source'] or '-':>8} {x['name']:<20} {cls:<11} n {x['n']:3d} ref {x['ref_n']:3d} "
                  f"ratio {fr(x['vs_ref'])} {x['flag']}")
    by = Counter()
    for l in contacts:
        m = re.search(r"on (\S+) - contact: globule #\d+ (\d+) ms after it formed, ([\d.]+) yd from it, (\d+) Eternal Venom", l)
        if m:
            by[(m.group(1), role.get(m.group(1), "?"))] += 1
            print(f"    contact t={rx.search(l).group(1)}s {m.group(1)} ({role.get(m.group(1), '?')}) {m.group(2)} ms after it formed, "
                  f"{float(m.group(3)):.1f} yd, {m.group(4)} stack(s) before")
    print("  soakers: " + ", ".join(f"{n} ({ro}) x{c}" for (n, ro), c in by.most_common()))
