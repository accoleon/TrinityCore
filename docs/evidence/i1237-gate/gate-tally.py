#!/usr/bin/env python3
"""Item 1237: one row per Den of Nalorakk finder instance for the Hoardmonger offering gate (boss 241812, world state 28803).
Usage: gate-tally.py <bots-events.sqlite> --since-ms T [--until-ms T]
Per instance: tank, gate done (value/needed, seconds), gate failed rows, gate.use gave_up rows (spawn, best yd),
Group.lead.regroup gave_up rows (hold, straggler, yd), the longest pull/walk holding series without a gave_up,
and the Group.lead.sight rows (core LOS vs the shared eye test)."""
import json
import sqlite3
import sys

db = sys.argv[1]
args = sys.argv[2:]
since = int(args[args.index("--since-ms") + 1]) if "--since-ms" in args else 0
until = int(args[args.index("--until-ms") + 1]) if "--until-ms" in args else 1 << 62

con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT e.t, b.name, e.feature, e.type, e.payload FROM event e LEFT JOIN bot b ON b.guid = e.guid "
                   "WHERE e.subsystem = 'Group' AND e.t BETWEEN ? AND ? AND "
                   "((e.feature = 'gate') OR (e.feature = 'lead' AND e.type IN ('regroup', 'sight'))) ORDER BY e.t",
                   (since, until)).fetchall()

inst = {}
for t, name, feature, typ, payload in rows:
    p = json.loads(payload)
    i = p.get("instance_id")
    if i is None:
        continue
    r = inst.setdefault(i, {"tank": None, "done": None, "failed": [], "use_gave_up": [], "regroup_gave_up": [],
                            "sight": [], "series": {}, "unbounded": []})
    if feature == "gate":
        if p.get("boss") not in (None, 241812):
            continue
        r["tank"] = r["tank"] or name
        if typ == "done":
            r["done"] = f"{p.get('value')}/{p.get('needed')} at {p.get('s'):.0f}s"
        elif typ == "failed":
            r["failed"].append(f"{p.get('reason')} value {p.get('value')}")
        elif typ == "use" and p.get("result") == "gave_up":
            r["use_gave_up"].append(f"{p.get('reason')} spawn {p.get('spawn')} {p.get('best_yd', 0):.1f}yd")
    elif typ == "regroup":
        # A holding series is one hold's holding rows (relogged every 15 s) with no gap over 20 s; it is bounded
        # when it ends in its gave_up row or stops before GatherTimeoutSeconds (45 s) plus one relog.
        hold = p.get("hold")
        key = (hold, name)
        cur = r["series"].get(key)
        if p.get("result") == "holding":
            if cur and t - cur[1] <= 20000:
                cur[1] = t
            else:
                if cur and (cur[1] - cur[0]) > 60000:
                    r["unbounded"].append(f"{hold} {(cur[1] - cur[0]) / 1000:.0f}s")
                r["series"][key] = [t, t]
        elif p.get("result") == "gave_up":
            r["regroup_gave_up"].append(f"{hold}:{p.get('straggler')} {p.get('straggler_yd', 0):.0f}yd")
            if cur and t - cur[0] > 60000:
                r["unbounded"].append(f"{hold} {(t - cur[0]) / 1000:.0f}s to its gave_up")
            r["series"].pop(key, None)
    elif typ == "sight":
        r["sight"].append(f"{p.get('member')} core {p.get('core_los')} eyes {p.get('eyes_meet')} {p.get('yd', 0):.1f}yd")

for r in inst.values():
    for (hold, _), cur in r["series"].items():
        if cur[1] - cur[0] > 60000:
            r["unbounded"].append(f"{hold} {(cur[1] - cur[0]) / 1000:.0f}s")
print("instance | tank | gate done | gate failed | gate.use gave_up | regroup gave_up (hold:straggler) | holds past 60 s without gave_up | sight rows")
for i in sorted(inst):
    r = inst[i]
    print(f"{i} | {r['tank']} | {r['done']} | {'; '.join(r['failed']) or '-'} | {'; '.join(r['use_gave_up']) or '-'} | "
          f"{'; '.join(r['regroup_gave_up']) or '-'} | {'; '.join(r['unbounded']) or '-'} | {len(r['sight'])}")
print("gate done in", sum(1 for r in inst.values() if r["done"]), "of", len(inst), "instances")
