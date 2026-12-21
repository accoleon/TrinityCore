#!/usr/bin/env python3
"""Per party: the first stand (the tank's first `pull chain` row with result `stand`), the tank's and the healer's first
death after it, wipes, the highest route pull reached (`Group.pull.route_pull`), and the healer's healing per member
(effective k/s, stand 0-30 s, cut at the healer's death).

Usage: survival_cg.py DB RUN SUFFIX [SUFFIX ...]"""
import json, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
RUN = int(sys.argv[2])
BASES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}


def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g


first = lambda sql, *a: db.execute(sql, a).fetchone()[0]
print(f"run {RUN}: suffix | stand reached | tank death after stand s | healer death after stand s | wipes | max route pull | healer effective k/s on: tank / self / damage dealers (stand 0-30 s)")
rows = []
for suf in sys.argv[3:]:
    g = {r: member(b, suf) for b, r in BASES.items()}
    if not g["Brewmaster"]:
        continue
    names = {first("SELECT name FROM bot WHERE guid=?", v): r for r, v in g.items() if v}
    stand = first("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", RUN, g["Brewmaster"])
    rp = first(f"SELECT max(json_extract(payload,'$.route_pull')) FROM event WHERE run_id=? AND guid IN ({','.join(str(v) for v in g.values() if v)}) AND feature='pull' AND type='route_pull'", RUN)
    wipes = first("SELECT count(*) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='wipe'", RUN, g["Brewmaster"])
    if not stand:
        rows.append((suf, False, None, None, wipes, rp, None))
        print(f"{suf} | no | - | - | {wipes} | {rp} | -")
        continue
    td = first("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", RUN, g["Brewmaster"], stand - 500)
    hd = first("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", RUN, g["Restoration"], stand - 500)
    end = min(x for x in (hd, stand + 30000) if x)
    secs = max(1.0, (end - stand) / 1000)
    by = {"tank": 0, "self": 0, "dps": 0}
    for p, in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='done' AND t BETWEEN ? AND ?", (RUN, g["Restoration"], stand, end)):
        d = json.loads(p); r = names.get(d.get("target"))
        if r:
            by["tank" if r == "Brewmaster" else "self" if r == "Restoration" else "dps"] += d.get("effective") or 0
    tds = (td - stand) / 1000 if td else None; hds = (hd - stand) / 1000 if hd else None
    rows.append((suf, True, tds, hds, wipes, rp, {k: v / secs / 1000 for k, v in by.items()}))
    print(f"{suf} | yes | {'none' if tds is None else f'{tds:+.1f}'} | {'none' if hds is None else f'{hds:+.1f}'} | {wipes} | {rp} | "
          f"{by['tank'] / secs / 1000:.0f} / {by['self'] / secs / 1000:.0f} / {by['dps'] / secs / 1000:.0f}")
st = [r for r in rows if r[1]]
med = lambda v: statistics.median(v) if v else float("nan")
print(f"stands {len(st)}/{len(rows)}; tank alive at +30 s {sum(1 for r in st if r[2] is None or r[2] > 30)}/{len(st)}, healer alive at +30 s "
      f"{sum(1 for r in st if r[3] is None or r[3] > 30)}/{len(st)}; median tank death {med([r[2] for r in st if r[2] is not None]):+.1f} s, "
      f"healer {med([r[3] for r in st if r[3] is not None]):+.1f} s; route pull 10 reached {sum(1 for r in rows if (r[5] or 0) >= 10)}/{len(rows)}; "
      f"median healer k/s tank/self/dps {med([r[6]['tank'] for r in st]):.0f} / {med([r[6]['self'] for r in st]):.0f} / {med([r[6]['dps'] for r in st]):.0f}")
