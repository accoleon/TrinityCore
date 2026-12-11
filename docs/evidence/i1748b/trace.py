#!/usr/bin/env python3
"""The coordination decisions of one encounter (or one dungeon instance), in time order, relative to its start:
Combat.timeline.kick_assign/kick_skip/external/group_cooldown, Combat.rotation.interrupt (kick, claim_*,
kick_result), Combat.encounter.tank_swap/soak/walk_out/priority_mark/tactic.

usage: trace.py SQLITE enc ID RUN         (an encounter row: its opened..ended window, its instance's members)
       trace.py SQLITE inst ID RUN        (a whole dungeon run; times relative to the first pull of each pull number)
"""
import json
import sqlite3
import sys

KINDS = [("Combat", "timeline", t) for t in ("kick_assign", "kick_skip", "external", "group_cooldown")] + \
        [("Combat", "rotation", "interrupt")] + \
        [("Combat", "encounter", t) for t in ("tank_swap", "soak", "walk_out", "priority_mark", "tactic", "intercept")]
FIELDS = ("what", "caster", "spell", "spell_name", "assigned", "rank", "why", "healer", "target", "external_spell",
          "result", "holder", "victim_entry", "reason", "verb", "boss", "mark", "aura")


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    mode, ident, run = sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
    names = dict(db.execute("select guid, name from bot"))
    if mode == "enc":
        inst, start, end = db.execute("select instance_id, opened_ms, ended_ms from encounter where id=?", (ident,)).fetchone()
    else:
        inst = ident
        start, end = db.execute("select min(t), max(t) from event where json_extract(payload,'$.instance_id')=? and run_id=?", (inst, run)).fetchone()
    members = {g for (g, p) in db.execute(
        "select guid, payload from event where subsystem='Group' and feature='run' and type in ('enter','sync') and guid is not null and run_id=?", (run,))
        if json.loads(p).get("instance_id") == inst}
    q = ",".join(str(m) for m in members) or "0"
    member_names = {names.get(m) for m in members}
    cond = " or ".join(f"(subsystem='{s}' and feature='{f}' and type='{t}')" for s, f, t in KINDS)
    pull_start = start
    pull_n = 0
    rows = db.execute(
        f"select t, guid, subsystem, feature, type, payload from event where t>=? and t<=? and run_id={run} and "
        f"(({cond}) and (guid in ({q}) or guid is null or by='framework') or "
        f"(subsystem='Group' and feature='pull' and type='pull' and json_extract(payload,'$.instance_id')=?)) order by t, id",
        (start, end, inst))
    for t, guid, s, f, ty, payload in rows:
        p = json.loads(payload)
        if (s, f, ty) == ("Group", "pull", "pull"):
            if mode == "inst" and p.get("result") == "pulling" and p.get("pull_n") != pull_n:
                pull_n = p.get("pull_n")
                pull_start = t
                print(f"--- pull {pull_n} {p.get('name')}")
            continue
        if not guid:
            who = [p[k] for k in ("assigned", "holder", "healer") if k in p]
            if who and not any(w in member_names for w in who):
                continue
        detail = " ".join(f"{k}={p[k]}" for k in FIELDS if k in p and p[k] not in ("", None))
        who = names.get(guid, "-") if guid else "-"
        print(f"{(t - pull_start) / 1000:8.1f} {f}.{ty:<15} {who:<13} {detail}")


if __name__ == "__main__":
    main()
