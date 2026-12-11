#!/usr/bin/env python3
"""Event counts per name for each finder run (instance) of a slice event log, scoped to the run's members and
its enter..end window; with --encounter, scoped to each encounter's opened..ended window.

usage: evcount.py SQLITE --run RUN_ID [--encounter]
"""
import json
import sqlite3
import sys

PREFIXES = ("Group.run.", "Group.pull.", "Combat.encounter.", "Combat.timeline.", "Combat.rotation.interrupt")


def main():
    path = sys.argv[1]
    per_encounter = "--encounter" in sys.argv
    run = int(sys.argv[sys.argv.index("--run") + 1])
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    runs = {}
    for t, payload in db.execute(
            "select t, payload from event where subsystem='Group' and feature='run' and type='enter' and run_id=?", (run,)):
        p = json.loads(payload)
        inst = p.get("instance_id")
        r = runs.setdefault(inst, {"start": t, "end": None, "group": p.get("group"), "members": set()})
        r["start"] = min(r["start"], t)
    for guid, payload in db.execute(
            "select guid, payload from event where subsystem='Group' and feature='run' and type in ('enter','sync') and run_id=?", (run,)):
        p = json.loads(payload)
        if p.get("instance_id") in runs and guid:
            runs[p["instance_id"]]["members"].add(guid)
    for t, payload in db.execute("select t, payload from event where subsystem='Group' and feature='run' and type='end' and run_id=?", (run,)):
        p = json.loads(payload)
        if p.get("instance_id") in runs:
            runs[p["instance_id"]]["end"] = t
    windows = []
    if per_encounter:
        for eid, inst, opened, ended, result, name in db.execute(
                "select id, instance_id, opened_ms, ended_ms, result, name from encounter where run_id=? order by id", (run,)):
            if inst in runs:
                windows.append((f"enc{eid} inst{inst} {result}", runs[inst]["members"], opened, ended))
    else:
        for inst, r in sorted(runs.items()):
            windows.append((f"inst{inst} {r['group']}", r["members"], r["start"], r["end"] or 1 << 62))
    bot_names = dict(db.execute("select guid, name from bot"))
    names = {}
    for label, members, start, end in windows:
        if not members:
            continue
        inst = int(label.split('inst')[1].split()[0])
        group = runs[inst]["group"] or ""
        party = int(group.rsplit("-", 1)[1], 16) if group else -1
        member_names = {bot_names.get(m) for m in members}
        counts = {}
        for guid, name, payload in db.execute(
                "select guid, subsystem||'.'||feature||'.'||type, payload from event where t >= ? and t <= ? and run_id=?", (start, end, run)):
            if not name.startswith(PREFIXES):
                continue
            p = json.loads(payload)
            if guid:
                if guid not in members:
                    continue
            elif "instance_id" in p:
                if p["instance_id"] != inst:
                    continue
            elif "party" in p:
                if p["party"] != party:
                    continue
            else:
                who = [p[k] for k in ("assigned", "holder", "healer", "member", "target") if k in p]
                if who and not any(w in member_names for w in who):
                    continue
            what = p.get("what", "")
            key = name + (f"[{what}]" if what and name == "Combat.rotation.interrupt" else "")
            counts[key] = counts.get(key, 0) + 1
        names[label] = counts
    labels = list(names)
    keys = sorted({k for c in names.values() for k in c})
    print("| event | " + " | ".join(labels) + " |")
    print("|---|" + "---|" * len(labels))
    for k in keys:
        print(f"| {k} | " + " | ".join(str(names[l].get(k, 0)) for l in labels) + " |")


if __name__ == "__main__":
    main()
