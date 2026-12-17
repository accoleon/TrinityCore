#!/usr/bin/env python3
"""Per pull of one encounter: the pull plan's assignees against the orders issued (item 1782).

Usage: plan_share.py <bots-events.sqlite> [--encounter 3470] [--ids 1,2,...] [--json out.json]

Reads a slice's bots-events.sqlite read-only. A pull is an `encounter` row; its party is the one whose
Group.controller.plan rows name the pull's instance; its orders are that party's Group.controller.order rows in state
`issued` between the encounter's open and end.

Per pull it prints: kill time, deaths, the plan versions and their reasons (pull, phase, death, refusal), the share of
issued kick / group cooldown / external / soak / walk-out / stand orders that carry a plan entry, and per kind the
orders given to the entry's own member (`plan_same_bot`). An order of a planned entry given to another member is
classed by the entry as it stood at the order (the latest plan version before it, with the `plan_assign` rows applied):
`none` - the entry named no member; `dead` - its member was dead; `refused` - its member refused an order of that kind
in the 15 s before; `busy` - its member held another open order of that kind; `spent` - its member had landed an order
of that kind in the 120 s before (its spell on cooldown, a second need in the window going to another member); `other` -
none of these (listed).
Before the change the orders carry no `plan_same_bot` field when the party had no plan.
"""
import argparse
import json
import sqlite3
import statistics
import sys

COUNTED = ("kick", "group_cooldown", "external", "soak", "walk_out", "stand", "spread", "stack")
ASSIGNED = ("kick", "group_cooldown", "external", "soak", "walk_out")


def rows(db, sql, args=()):
    return db.execute(sql, args).fetchall()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("db")
    ap.add_argument("--encounter", type=int, default=3470)
    ap.add_argument("--ids")
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    encs = rows(db, "select id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=? order by id", (a.encounter,))
    if a.ids:
        want = {int(x) for x in a.ids.split(",")}
        encs = [e for e in encs if e[0] in want]
    out = []
    pooled = {}
    for enc_id, inst, opened, ended, result in encs:
        plans = rows(db, "select t, payload from event where subsystem='Group' and feature='controller' and type='plan' "
                         "and json_extract(payload,'$.instance')=? and t between ? and ? order by t",
                     (inst, opened - 900000, ended + 2000))
        if not plans:
            print(f"== encounter {enc_id} (instance {inst}): no plan rows")
            continue
        party = json.loads(plans[-1][1])["party"]
        deaths = rows(db, "select count(*) from encounter_death where encounter=?", (enc_id,))[0][0]
        dead_at = {}
        for name, t in rows(db, "select p.name, d.t_ms from encounter_death d join encounter_player p "
                                "on p.encounter=d.encounter and p.guid=d.guid where d.encounter=?", (enc_id,)):
            dead_at.setdefault(name, []).append(t)
        versions = []
        plan_rows = []
        for t, p in plans:
            j = json.loads(p)
            versions.append({"version": j["version"], "reason": j["reason"], "before_pull": j["before_pull"],
                             "at_ms": j["at_ms"], "entries": j["entries"]})
            plan_rows.append((t, {e["id"]: e for e in j["plan"]}))
        assigns = rows(db, "select t, payload from event where subsystem='Group' and feature='controller' and type='plan_assign' "
                           "and json_extract(payload,'$.instance')=? and t between ? and ? order by t", (inst, opened - 5000, ended + 2000))
        assigns = [(t, json.loads(p)) for t, p in assigns]
        events = rows(db, "select t, payload from event where subsystem='Group' and feature='controller' and type='order' "
                          "and json_extract(payload,'$.party')=? and t between ? and ? order by t", (party, opened - 5000, ended + 2000))
        events = [(t, json.loads(p)) for t, p in events]

        def entry_at(entry_id, t):
            entry = None
            for pt, entries in plan_rows:
                if pt <= t and entry_id in entries:
                    entry = dict(entries[entry_id])
            if entry is None:
                return None
            for at, j in assigns:
                if at <= t and j["entry"] == entry_id:
                    entry["bot"] = j.get("bot") or entry.get("bot")
                    entry["bots"] = j.get("bots") or []
            return entry

        per = {}
        unexplained = []
        for t, j in events:
            if j["state"] != "issued" or t < opened:
                continue
            k = j["kind"]
            d = per.setdefault(k, {"issued": 0, "planned": 0, "unplanned": 0, "no_plan": 0, "same": 0,
                                   "none": 0, "dead": 0, "refused": 0, "busy": 0, "spent": 0, "other": 0})
            d["issued"] += 1
            plan = j.get("plan")
            if plan == "planned":
                d["planned"] += 1
            elif plan == "unplanned":
                d["unplanned"] += 1
            else:
                d["no_plan"] += 1
            if plan != "planned" or k not in ASSIGNED:
                continue
            if j.get("plan_same_bot"):
                d["same"] += 1
                continue
            entry = entry_at(j["plan_entry"], t)
            names = []
            if entry:
                if entry.get("bot"):
                    names.append(entry["bot"])
                names += entry.get("bots") or []
            if not names:
                d["none"] += 1
                continue
            if any(any(dt <= t for dt in dead_at.get(n, [])) for n in names):
                d["dead"] += 1
                continue
            refused = [e for et, e in events if t - 15000 <= et <= t and e["kind"] == k and e["state"] == "refused" and e["bot"] in names]
            if refused:
                d["refused"] += 1
                continue
            busy = False
            for n in names:
                last = {}
                for et, e in events:
                    if et > t:
                        break
                    if e["kind"] == k and e["bot"] == n:
                        last[e["order_id"]] = e["state"]
                if any(s in ("issued", "accepted", "fired") for s in last.values()):
                    busy = True
            if busy:
                d["busy"] += 1
                continue
            if any(t - 120000 <= et < t and e["kind"] == k and e["state"] == "landed" and e["bot"] in names for et, e in events):
                d["spent"] += 1
                continue
            d["other"] += 1
            unexplained.append({"t_ms": t - opened, "kind": k, "bot": j["bot"], "entry": j["plan_entry"],
                                "planned": names[:3], "reason": j.get("reason")})
        counted_issued = sum(per[k]["issued"] for k in per if k in COUNTED)
        counted_planned = sum(per[k]["planned"] for k in per if k in COUNTED)
        death_replans = [v for v in versions if v["reason"].startswith("death:") and not v["before_pull"]]
        r = {"encounter": enc_id, "instance": inst, "party": party, "result": result, "duration_s": round((ended - opened) / 1000.0, 1),
             "deaths": deaths, "versions": versions, "orders": per, "counted_issued": counted_issued,
             "counted_planned": counted_planned, "share": round(counted_planned / counted_issued, 4) if counted_issued else None,
             "death_replans": len(death_replans), "unexplained": unexplained}
        out.append(r)
        print(f"== encounter {enc_id} instance {inst} party {party}: {result} {r['duration_s']} s, deaths {deaths}")
        print(f"   versions {len(versions)}: " + "; ".join(f"v{v['version']} {'pre ' if v['before_pull'] else ''}{v['at_ms']} {v['reason']}"
                                                    for v in versions))
        print(f"   orders issued (counted kinds) {counted_issued}, from a plan entry {counted_planned}"
              f" = {100.0 * r['share'] if r['share'] is not None else float('nan'):.1f}%")
        print("     kind            issued planned unplan noplan | same-bot  none dead refused busy spent other")
        for k in sorted(per):
            d = per[k]
            p = pooled.setdefault(k, {x: 0 for x in d})
            for x in d:
                p[x] += d[x]
            same = f"{d['same']:>8} {d['none']:>5} {d['dead']:>4} {d['refused']:>7} {d['busy']:>4} {d['spent']:>5} {d['other']:>5}" if k in ASSIGNED else ""
            print(f"     {k:<15} {d['issued']:>6} {d['planned']:>7} {d['unplanned']:>6} {d['no_plan']:>6} | {same}")
        for u in unexplained:
            print(f"     unexplained: {u}")
    if out:
        print(f"== pooled: {len(out)} pulls; kill median {statistics.median([r['duration_s'] for r in out]):.1f} s, worst "
              f"{max(r['duration_s'] for r in out):.1f} s; deaths {sum(r['deaths'] for r in out)}; re-plans after a death "
              f"{sum(r['death_replans'] for r in out)}")
        ti = sum(r["counted_issued"] for r in out)
        tp = sum(r["counted_planned"] for r in out)
        print(f"   orders {ti}, from a plan entry {tp} = {100.0 * tp / ti if ti else float('nan'):.1f}%")
        for k in sorted(pooled):
            d = pooled[k]
            if k in ASSIGNED and d["planned"]:
                print(f"   {k:<15} planned {d['planned']:>4}  same bot {d['same']:>4} = {100.0 * d['same'] / d['planned']:.1f}%"
                      f"  (none {d['none']}, dead {d['dead']}, refused {d['refused']}, busy {d['busy']}, spent {d['spent']}, other {d['other']})")
    if a.json:
        with open(a.json, "w") as f:
            json.dump(out, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
