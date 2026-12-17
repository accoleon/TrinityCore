#!/usr/bin/env python3
"""Per trash pack of the raid finder wing 3316 runs (The Venomous Abyss, map 3004) in one event log: time to kill,
damage taken, deaths, the pack planner's decision and its Mark / CrowdControl orders, per raid, paired across raids by
the pull's first creature (entry and spawn position). Boss kills and total trash time per raid.

usage: packs.py EVENTS.sqlite --run N [--suffixes ba,bb,...] [--json OUT]

A pack is one `Group.pull.pull` pulling row to the instance's next `cleared` row. Its damage taken is the health removed
plus absorbed of every `Combat.damage.taken` row of the raid's bots inside that window; its deaths are the cleared row's run total less the
previous cleared row's. Packs pair by entry and lowest spawn id of the committed pack (`pack_spawns`).
The raid is the bots whose name ends with its two-letter suffix (the stage file's --suffix). A boss pull (Nek'zali,
Vexhul, Ithraz) is listed apart. Trash time: the sum of the trash packs' windows.
"""
import argparse
import json
import sqlite3
import statistics
import sys

BOSSES = {259927, 257361, 257368, 263050}
ENCOUNTERS = {3470: "Nek'zali", 3421: "Twin Fangs"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--run", type=int, required=True)
    ap.add_argument("--suffixes")
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    run = a.run
    names = dict(db.execute("select guid, name from bot"))
    want = set(a.suffixes.split(",")) if a.suffixes else None
    pulls = db.execute(
        "select t, guid, payload from event where run_id=? and subsystem='Group' and feature='pull' and type='pull' "
        "and map=3004 order by t", (run,)).fetchall()
    open_, packs, group_inst, inst_suffix, prev_deaths = {}, [], {}, {}, {}
    for t, guid, payload in pulls:
        p = json.loads(payload)
        inst = p.get("instance_id")
        suffix = names.get(guid, "??")[-2:]
        if p.get("group"):
            group_inst[int(p["group"].split("-")[-1], 16)] = inst
        if p.get("result") == "pulling":
            inst_suffix[inst] = suffix
            open_[inst] = dict(inst=inst, suffix=suffix, start=t, entry=p.get("entry"), name=p.get("name"),
                               pull_n=p.get("pull_n"), x=round(p.get("target_x", 0)), y=round(p.get("target_y", 0)),
                               spawns=p.get("pack_spawns", ""), picker=p.get("picker"))
        elif p.get("result") == "cleared" and inst in open_:
            pk = open_.pop(inst)
            total = p.get("deaths") or 0
            pk.update(end=t, kills=p.get("kills"), deaths=total - prev_deaths.get(inst, 0))
            prev_deaths[inst] = total
            packs.append(pk)
    if want:
        packs = [p for p in packs if p["suffix"] in want]
    raid = {}
    for guid, name in names.items():
        raid.setdefault(name[-2:], []).append(guid)
    plans = {}
    for t, payload in db.execute(
            "select t, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='pack_plan'",
            (run,)):
        p = json.loads(payload)
        plans.setdefault(group_inst.get(p.get("party")), []).append((t, p))
    orders = {}
    for t, payload in db.execute(
            "select t, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='order' "
            "and json_extract(payload,'$.kind') in ('mark','crowd_control') order by id", (run,)):
        p = json.loads(payload)
        orders.setdefault(group_inst.get(p.get("party")), []).append((t, p))
    for pk in packs:
        guids = raid.get(pk["suffix"], [])
        q = ("select coalesce(sum(json_extract(payload,'$.health_removed') + json_extract(payload,'$.absorbed')),0) "
             "from event where run_id=? and subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? "
             f"and guid in ({','.join('?' * len(guids)) or 'NULL'})")
        pk["taken"] = db.execute(q, (run, pk["start"], pk["end"], *guids)).fetchone()[0]
        pk["ttk"] = (pk["end"] - pk["start"]) / 1000.0
        spawns = [int(x) for x in pk["spawns"].split(",") if x]
        pk["key"] = f'pack#{min(spawns)}' if spawns else f'{pk["entry"]}@{pk["x"]},{pk["y"]}'
        pk["boss"] = pk["entry"] in BOSSES
        inside = [p for t, p in plans.get(pk["inst"], []) if pk["start"] - 1000 <= t <= pk["end"]]
        pk["plans"] = len(inside)
        pk["pre_pull"] = sum(1 for p in inside if p.get("pre_pull"))
        pk["marked"] = any(p.get("mark") for p in inside)
        pk["controlled"] = any(p.get("control") for p in inside)
        pk["why"] = ",".join(sorted(set(p.get("why", "") for p in inside)))
        first = next((p for p in inside), None)
        pk["proj"] = (dict(mobs=first.get("mobs"), def_kill=first.get("default_kill_s"), ord_kill=first.get("ordered_kill_s"),
                           cc_kill=first.get("controlled_kill_s"), def_taken=first.get("default_taken"),
                           ord_taken=first.get("ordered_taken"), cc_taken=first.get("controlled_taken"),
                           ord_low=first.get("ordered_lowest_pct"), cc_low=first.get("controlled_lowest_pct"),
                           controllers=first.get("controllers"), why=first.get("why")) if first else None)
        # The orders issued inside the pack's window (from 1 s before its pull row: a plan before the pull is made in
        # the same tick as the row), their final state and whether any row acknowledged them, over the whole log.
        rows_by_oid = {}
        for t, p in orders.get(pk["inst"], []):
            rows_by_oid.setdefault(p.get("order_id"), []).append((t, p))
        last, acked = {}, set()
        for oid, lst in rows_by_oid.items():
            issued = next((t for t, p in lst if p.get("state") == "issued"), None)
            if issued is None or not (pk["start"] - 1000 <= issued <= pk["end"]):
                continue
            last[oid] = lst[-1][1]
            if any(p.get("state") in ("accepted", "refused") for t, p in lst):
                acked.add(oid)
        pk["orders"] = {}
        for oid, p in last.items():
            k = f'{p.get("kind")}:{p.get("state")}:{p.get("reason") or ""}'
            pk["orders"][k] = pk["orders"].get(k, 0) + 1
        pk["orders_n"] = len(last)
        pk["orders_unacked"] = sum(1 for oid in last if oid not in acked)
        pk["broken_own"] = sum(1 for p in last.values() if p.get("reason") == "broken_own")
    print(f"run {run}: {len(packs)} pulls over {len(set(p['inst'] for p in packs))} instances")
    print("== per raid ==")
    print("suffix inst trash_pulls trash_s taken_trash deaths_trash  boss kills (s) / deaths")
    encs = db.execute("select e.id, e.encounter_id, e.opened_ms, e.ended_ms, e.result from encounter e order by e.opened_ms").fetchall()
    per_raid = {}
    for inst in sorted(set(p["inst"] for p in packs)):
        lst = [p for p in packs if p["inst"] == inst and not p["boss"]]
        sfx = inst_suffix.get(inst)
        guids = raid.get(sfx, [])
        bosses = []
        for eid, encid, opened, ended, result in encs:
            n = db.execute(f"select count(*), coalesce(sum(deaths),0) from encounter_player where encounter=? and guid in ({','.join('?' * len(guids)) or 'NULL'})",
                           (eid, *guids)).fetchone() if guids else (0, 0)
            if n[0]:
                bosses.append(dict(encounter=ENCOUNTERS.get(encid, encid), result=result,
                                   kill_s=(ended - opened) / 1000 if ended else None, deaths=n[1]))
        per_raid[sfx] = dict(inst=inst, trash_pulls=len(lst), trash_s=sum(p["ttk"] for p in lst),
                             taken=sum(p["taken"] for p in lst), deaths=sum(p["deaths"] for p in lst), bosses=bosses)
        r = per_raid[sfx]
        bs = "; ".join(f'{b["encounter"]} {b["result"]} {b["kill_s"]:.1f}/{b["deaths"]}' if b["kill_s"] else f'{b["encounter"]} {b["result"]}' for b in bosses)
        print(f'{sfx:6} {inst:4} {r["trash_pulls"]:11} {r["trash_s"]:7.1f} {r["taken"]:11.0f} {r["deaths"]:12}  {bs}')
    ends = db.execute(
        "select json_extract(payload,'$.instance_id'), json_extract(payload,'$.deaths'), json_extract(payload,'$.wipes'), "
        "json_extract(payload,'$.seconds'), json_extract(payload,'$.done') || '/' || json_extract(payload,'$.total'), "
        "json_extract(payload,'$.ended_by') from event where run_id=? and subsystem='Group' and feature='run' and type='end' "
        "and map=3004 order by 1", (run,)).fetchall()
    print("== run.end: inst deaths wipes seconds bosses ended_by ==")
    for e in ends:
        print(*e)
    print("== per pack, paired by its first creature (median over raids) ==")
    by = {}
    for pk in packs:
        by.setdefault(pk["key"], []).append(pk)
    print(f'{"key":24} {"name":24} n  ttk_med ttk_max  taken_med  taken_max deaths marked ctrl orders unacked broken  why')
    rows = []
    for key, lst in sorted(by.items(), key=lambda kv: statistics.median(p["pull_n"] for p in kv[1])):
        ttk = [p["ttk"] for p in lst]
        tk = [p["taken"] for p in lst]
        r = dict(key=key, name=lst[0]["name"], boss=lst[0]["boss"], n=len(lst), ttk_med=statistics.median(ttk), ttk_max=max(ttk),
                 taken_med=statistics.median(tk), taken_max=max(tk), deaths=sum(p["deaths"] for p in lst),
                 marked=sum(1 for p in lst if p["marked"]), controlled=sum(1 for p in lst if p["controlled"]),
                 orders=sum(p["orders_n"] for p in lst), unacked=sum(p["orders_unacked"] for p in lst),
                 broken=sum(p["broken_own"] for p in lst), why=",".join(sorted(set(p["why"] for p in lst if p["why"]))),
                 per_raid={p["suffix"]: [p["ttk"], p["taken"], p["deaths"]] for p in lst})
        rows.append(r)
        print(f'{key:24} {r["name"][:24]:24} {r["n"]}  {r["ttk_med"]:7.1f} {r["ttk_max"]:7.1f} {r["taken_med"]:10.0f} {r["taken_max"]:10.0f} '
              f'{r["deaths"]:6} {r["marked"]:6} {r["controlled"]:4} {r["orders"]:6} {r["unacked"]:7} {r["broken"]:6}  {r["why"]}')
    if a.json:
        with open(a.json, "w") as f:
            json.dump(dict(run=run, packs=packs, rows=rows, raids=per_raid, ends=ends), f, indent=1)


if __name__ == "__main__":
    sys.exit(main())
