#!/usr/bin/env python3
"""Item 1244: walk-hold sight tally from a slice's bot event log (read-only).
Usage: walk-sight-tally.py <bots-events.sqlite> --since-ms T --until-ms T [--max-instance N]
Counts Group.lead.regroup holding rows (hold walk) and those 'out of line of sight' with the straggler inside the
gather radius; per hold series (consecutive holding rows of one group, gaps < 5 s) the span and the seconds to the
group's next regroup row (gathered) or the end of the series; every gave_up row of hold walk/use_link with
straggler_yd < 12; follow.stop phase=none and follow.unstick counts."""
import json, re, sqlite3, sys
db = sys.argv[1]; a = sys.argv[2:]
since = int(a[a.index("--since-ms") + 1]); until = int(a[a.index("--until-ms") + 1])
maxi = int(a[a.index("--max-instance") + 1]) if "--max-instance" in a else 1 << 30
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = []
for t, name, ft, typ, pl in con.execute("SELECT e.t,b.name,e.feature,e.type,e.payload FROM event e LEFT JOIN bot b ON b.guid=e.guid "
        "WHERE e.subsystem='Group' AND e.t BETWEEN ? AND ? ORDER BY e.t", (since, until)):
    p = json.loads(pl)
    if (p.get("instance_id") or 0) > maxi: continue
    rows.append((t, name, ft, typ, p))
reg = [r for r in rows if r[2] == "lead" and r[3] == "regroup"]
walk = [r for r in reg if r[4].get("result") == "holding" and r[4].get("hold") == "walk"]
pull = [r for r in reg if r[4].get("result") == "holding" and r[4].get("hold") == "pull"]
def yd(r):
    m = re.search(r"is (\d+) yd back", r[4].get("why", "")); return int(m.group(1)) if m else None
blind = [r for r in walk if "out of line of sight" in r[4].get("why", "")]
blind_in = [r for r in blind if yd(r) is not None and yd(r) <= 12]
print(f"walk holding rows {len(walk)}; pull holding rows {len(pull)}")
print(f"walk holding 'out of line of sight' rows {len(blind)}; with straggler <= 12 yd {len(blind_in)}")
print("\nwalk hold series (group, rows, first-last s, straggler(s), blind rows, s to next regroup row / gathered):")
by = {}
for r in walk: by.setdefault(r[4]["group"], []).append(r)
for g, rs in sorted(by.items()):
    series = [[rs[0]]]
    for r in rs[1:]:
        (series[-1].append(r) if r[0] - series[-1][-1][0] < 5000 else series.append([r]))
    for s in series:
        nb = sum("out of line of sight" in x[4]["why"] for x in s)
        nxt = next((x for x in reg if x[4]["group"] == g and x[0] > s[-1][0] and x[4].get("result") in ("gathered", "strung_out")), None)
        end = f"{(nxt[0] - s[-1][0]) / 1000:.1f}s to {nxt[4]['result']}" if nxt else "no later regroup row"
        print(f"  {g[-3:]} {len(s)} rows {(s[-1][0] - s[0][0]) / 1000:.1f}s {sorted({(x[4]['why'].split(chr(39)) + ['-', '-'])[1] for x in s})} blind={nb} {end}"
              + (" BLIND-IN-RADIUS" if any(x in blind_in for x in s) else ""))
print("\ngave_up rows (hold walk/use_link/pull):")
for r in reg:
    p = r[4]
    if p.get("result") == "gave_up":
        print(f"  t={r[0]} {p['group'][-3:]} hold={p.get('hold')} straggler={p.get('straggler')} yd={p.get('straggler_yd'):.1f} "
              f"straggler_sight={p.get('straggler_sight')} timeout_s={p.get('timeout_s')}"
              + ("  <12yd walk/use_link" if p.get("hold") in ("walk", "use_link") and p.get("straggler_yd", 99) < 12 else ""))
print("\nstrung_out rows with blind member:", sum(1 for r in reg if r[4].get("result") == "strung_out" and r[4].get("blind")))
stop = [r for r in rows if r[2] == "follow" and r[3] == "stop"]
print("follow.stop phase=none:", sum(1 for r in stop if r[4].get("phase") == "none"), "of", len(stop),
      "; follow.unstick:", sum(1 for r in rows if r[2] == "follow" and r[3] == "unstick"))
print("Group.lead.sight rows:", sum(1 for r in rows if r[2] == "lead" and r[3] == "sight"))
