#!/usr/bin/env python3
"""Pairs packs.py --json outputs pack by pack (the committed pack's lowest spawn id), each side pooled over its files
(comma-separated): the median time to kill and damage taken on each side, the after/before ratios, deaths, and the
planner's marks, controls and orders on the after side. Trash packs only (boss pulls and boss adds apart); the totals per
raid and the boss kills follow.

usage: compare.py BEFORE.json[,BEFORE2.json] AFTER.json[,AFTER2.json]"""
import json
import statistics
import sys


def load(arg):
    rows, raids, packs = {}, {}, []
    for path in arg.split(","):
        d = json.load(open(path))
        raids.update(d["raids"])
        packs += d["packs"]
        for r in d["rows"]:
            acc = rows.setdefault(r["key"], dict(key=r["key"], name=r["name"], boss=r["boss"], per_raid={}, marked=0,
                                                 controlled=0, orders=0, unacked=0, broken=0, why=set()))
            acc["per_raid"].update(r["per_raid"])
            for k in ("marked", "controlled", "orders", "unacked", "broken"):
                acc[k] += r[k]
            acc["why"].update(w for w in r["why"].split(",") if w)
    for acc in rows.values():
        v = list(acc["per_raid"].values())
        acc["n"] = len(v)
        acc["ttk_med"] = statistics.median(x[0] for x in v)
        acc["taken_med"] = statistics.median(x[1] for x in v)
        acc["deaths"] = sum(x[2] for x in v)
    return rows, raids, packs


(rb, bb, _), (ra, ba, pa) = load(sys.argv[1]), load(sys.argv[2])
print(f'{"pack":16} {"name":22} {"n":>5} {"ttk_b":>6} {"ttk_a":>6} {"ttk_x":>5} {"taken_b":>8} {"taken_a":>8} {"tk_x":>5} '
      f'{"dth":>5} {"mark":>4} {"ctrl":>4} {"ord":>4} {"unack":>5} {"brk":>3}  why (after)')
sums = dict(tb=0.0, ta=0.0, kb=0.0, ka=0.0)
for key, r in rb.items():
    if r["boss"] or key not in ra or key.endswith("#0"):
        continue
    s = ra[key]
    tx = s["ttk_med"] / r["ttk_med"] if r["ttk_med"] else float("nan")
    kx = s["taken_med"] / r["taken_med"] if r["taken_med"] > 1e5 else float("nan")
    sums["tb"] += r["ttk_med"]; sums["ta"] += s["ttk_med"]; sums["kb"] += r["taken_med"]; sums["ka"] += s["taken_med"]
    print(f'{key:16} {r["name"][:22]:22} {r["n"]:>2}/{s["n"]:<2} {r["ttk_med"]:6.1f} {s["ttk_med"]:6.1f} {tx:5.2f} {r["taken_med"]/1e6:7.2f}M '
          f'{s["taken_med"]/1e6:7.2f}M {kx:5.2f} {r["deaths"]:>2}/{s["deaths"]:<2} {s["marked"]:4} {s["controlled"]:4} {s["orders"]:4} '
          f'{s["unacked"]:5} {s["broken"]:3}  {",".join(sorted(s["why"]))}')
print(f'sum of per-pack medians: time to kill {sums["tb"]:.1f} -> {sums["ta"]:.1f} s ({sums["ta"]/sums["tb"]:.3f}), '
      f'damage taken {sums["kb"]/1e6:.1f} -> {sums["ka"]/1e6:.1f} M ({sums["ka"]/sums["kb"]:.3f})')
print("== per raid ==")
for side, d in (("before", bb), ("after", ba)):
    for sfx, r in sorted(d.items()):
        bs = "; ".join(f'{x["encounter"]} {x["result"]} {x["kill_s"]:.1f} s/{x["deaths"]} deaths' for x in r["bosses"] if x["kill_s"])
        print(f'{side:6} {sfx} trash pulls {r["trash_pulls"]} trash {r["trash_s"]:.1f} s taken {r["taken"]/1e6:.1f} M deaths {r["deaths"]}  {bs}')
    tr = [r["trash_s"] for r in d.values()]
    tk = [r["taken"] for r in d.values()]
    dth = sum(r["deaths"] for r in d.values())
    wipes = sum(1 for r in d.values() for x in r["bosses"] if x["result"] != "kill")
    nk = [x["kill_s"] for r in d.values() for x in r["bosses"] if x["encounter"] == "Nek'zali" and x["kill_s"] and x["result"] == "kill"]
    tf = [x["kill_s"] for r in d.values() for x in r["bosses"] if x["encounter"] == "Twin Fangs" and x["kill_s"] and x["result"] == "kill"]
    bd = sum(x["deaths"] for r in d.values() for x in r["bosses"])
    print(f'{side:6} raids {len(d)}: median trash {statistics.median(tr):.1f} s (worst {max(tr):.1f}), trash damage taken median '
          f'{statistics.median(tk)/1e6:.1f} M (worst {max(tk)/1e6:.1f}), trash deaths {dth}, boss deaths {bd}, boss wipes {wipes}; '
          f'Nek\'zali median {statistics.median(nk):.1f} (worst {max(nk):.1f}, n {len(nk)}); Twin Fangs median '
          f'{statistics.median(tf):.1f} (worst {max(tf):.1f}, n {len(tf)})')
