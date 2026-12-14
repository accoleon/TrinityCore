#!/usr/bin/env python3
"""Per Nek'zali pull: the pull plan's rows against the orders issued (item 1782).

Reads a slice's bots-events.sqlite (read-only). For each kill or wipe of encounter 3470 (or --encounter), the party is
the one whose Group.controller.plan rows name the encounter's instance; the orders are that party's
Group.controller.order rows in state issued between the encounter's open and end.

Prints, per pull: kill time, deaths, the plan versions and their reasons (pull, phase, death, refusal), whether the
first plan was written before the pull, the share of issued kick, group cooldown, external, soak and position orders
that carry a plan entry, per kind, and each planned cast's planned against actual time (from the pull and from its
phase's start). --json writes the same as JSON.
"""
import argparse
import json
import sqlite3
import statistics
import sys

COUNTED = ("kick", "group_cooldown", "external", "soak", "walk_out", "stand", "spread", "stack")


def rows(db, sql, args=()):
    return db.execute(sql, args).fetchall()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("db")
    ap.add_argument("--encounter", type=int, default=3470)
    ap.add_argument("--ids", help="comma-separated encounter row ids (default: every pull of the encounter)")
    ap.add_argument("--json", help="write the per-pull results here")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    encs = rows(db, "select id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=? order by id", (a.encounter,))
    if a.ids:
        want = {int(x) for x in a.ids.split(",")}
        encs = [e for e in encs if e[0] in want]
    out = []
    for enc_id, inst, opened, ended, result in encs:
        plans = rows(db, "select t, payload from event where subsystem='Group' and feature='controller' and type='plan' "
                         "and json_extract(payload,'$.instance')=? and t between ? and ? order by t",
                     (inst, opened - 900000, ended + 2000))
        if not plans:
            print(f"encounter {enc_id} (instance {inst}): no plan rows")
            continue
        party = json.loads(plans[-1][1])["party"]
        deaths = rows(db, "select count(*) from encounter_death where encounter=?", (enc_id,))[0][0]
        versions = []
        for t, p in plans:
            j = json.loads(p)
            versions.append({"version": j["version"], "reason": j["reason"], "before_pull": j["before_pull"],
                             "at_ms": j["at_ms"], "entries": j["entries"], "t_rel_ms": t - opened})
        pull = rows(db, "select payload from event where subsystem='Group' and feature='controller' and type='plan_pull' "
                        "and json_extract(payload,'$.instance')=? and t between ? and ?", (inst, opened - 5000, ended))
        pull = json.loads(pull[0][0]) if pull else {}
        orders = rows(db, "select payload from event where subsystem='Group' and feature='controller' and type='order' "
                          "and json_extract(payload,'$.party')=? and json_extract(payload,'$.state')='issued' and t between ? and ?",
                      (party, opened, ended))
        per = {}
        for (p,) in orders:
            j = json.loads(p)
            k = j["kind"]
            d = per.setdefault(k, {"issued": 0, "planned": 0, "unplanned": 0, "no_plan": 0})
            d["issued"] += 1
            plan = j.get("plan")
            if plan == "planned":
                d["planned"] += 1
            elif plan == "unplanned":
                d["unplanned"] += 1
            else:
                d["no_plan"] += 1
        counted_issued = sum(per[k]["issued"] for k in per if k in COUNTED)
        counted_planned = sum(per[k]["planned"] for k in per if k in COUNTED)
        actual = rows(db, "select payload from event where subsystem='Group' and feature='controller' and type='plan_actual' "
                          "and json_extract(payload,'$.instance')=? and t between ? and ?", (inst, opened, ended))
        casts = []
        for (p,) in actual:
            j = json.loads(p)
            casts.append({"kind": j["kind"], "spell": j.get("spell"), "phase": j.get("phase"), "planned_ms": j["planned_ms"],
                          "actual_ms": j["actual_ms"], "phase_planned_ms": j.get("phase_planned_ms"),
                          "phase_actual_ms": j.get("phase_actual_ms"), "plan_version": j.get("plan_version")})
        death_replans = [v for v in versions if v["reason"].startswith("death:") and not v["before_pull"]]
        r = {"encounter": enc_id, "instance": inst, "party": party, "result": result, "duration_s": round((ended - opened) / 1000.0, 1),
             "deaths": deaths, "versions": versions, "planned_before_pull": pull.get("planned_before"),
             "built_before_ms": pull.get("built_before_ms"), "orders": per, "counted_issued": counted_issued,
             "counted_planned": counted_planned,
             "share": round(counted_planned / counted_issued, 4) if counted_issued else None,
             "death_replans": len(death_replans), "casts": casts}
        out.append(r)

        print(f"== encounter {enc_id} instance {inst} party {party}: {result} {r['duration_s']} s, deaths {deaths}")
        print(f"   plan written before the pull: {r['planned_before_pull']} ({r['built_before_ms']} ms before); versions {len(versions)}")
        for v in versions:
            print(f"     v{v['version']:<3} {'pre ' if v['before_pull'] else ''}at {v['at_ms']:>7} ms  entries {v['entries']:>4}  {v['reason']}")
        print(f"   orders issued in the pull (counted kinds): {counted_issued}, from a plan entry {counted_planned}"
              f" = {100.0 * r['share'] if r['share'] is not None else float('nan'):.1f}%")
        for k in sorted(per):
            d = per[k]
            mark = "" if k in COUNTED else "  (not counted)"
            print(f"     {k:<15} issued {d['issued']:>5}  planned {d['planned']:>5}  unplanned {d['unplanned']:>5}  no plan {d['no_plan']:>4}{mark}")
        by = {}
        for c in casts:
            if c["kind"] != "cast":
                print(f"   {c['kind']}: planned {c['planned_ms'] / 1000:.1f} s, actual {c['actual_ms'] / 1000:.1f} s")
                continue
            by.setdefault(c["spell"], []).append(c)
        print("   planned casts: spell  n  |actual-planned| from the pull (median, max)  from the phase start (median, max)")
        for spell, cs in sorted(by.items()):
            d1 = [abs(c["actual_ms"] - c["planned_ms"]) for c in cs]
            d2 = [abs(c["phase_actual_ms"] - c["phase_planned_ms"]) for c in cs if c["phase_actual_ms"] is not None and c["phase_actual_ms"] >= 0]
            print(f"     {spell:>8} {len(cs):>2}  {statistics.median(d1) / 1000:6.1f} {max(d1) / 1000:6.1f}"
                  + (f"   {statistics.median(d2) / 1000:6.1f} {max(d2) / 1000:6.1f}" if d2 else ""))
    if out:
        shares = [r["share"] for r in out if r["share"] is not None]
        ti = sum(r["counted_issued"] for r in out)
        tp = sum(r["counted_planned"] for r in out)
        print(f"== pooled: {len(out)} pulls, orders {ti}, planned {tp} = {100.0 * tp / ti if ti else float('nan'):.1f}%;"
              f" per pull median {100 * statistics.median(shares):.1f}%, worst {100 * min(shares):.1f}%;"
              f" kill median {statistics.median([r['duration_s'] for r in out]):.1f} s, worst {max(r['duration_s'] for r in out):.1f} s;"
              f" deaths {sum(r['deaths'] for r in out)}; re-plans after a death {sum(r['death_replans'] for r in out)}")
    if a.json:
        with open(a.json, "w") as f:
            json.dump(out, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
