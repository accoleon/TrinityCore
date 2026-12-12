#!/usr/bin/env python3
"""Movement owner counts of a slice event log, per encounter (its opened..ended window, the bots of its encounter_player rows):
Movement.owner.refused summed by (owner, asker, caller) (each row's `count` is the refusals it stands for),
claims per owner, and the walk-out moves another layer replaced (Combat.encounter.move why=walk_out
prev_ours=false prev_active_type=5, CHASE_MOTION_TYPE), split into a walk's first order and a mid-walk replacement, with the caller events of the same bot in the 600 ms before each one
(kick_step_in, kick_engage, face_hold_end, Movement.owner.refused).

usage: owners.py SQLITE RUN_ID [RUN_ID...]
"""
import collections
import json
import sqlite3
import sys


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    names = dict(db.execute("select guid, name from bot"))
    for run in map(int, sys.argv[2:]):
        encs = db.execute("select id, encounter_id, instance_id, opened_ms, ended_ms, result from encounter where run_id=? order by id",
                          (run,)).fetchall()
        for enc, eid, inst, start, end, result in encs:
            print(f"== run {run} enc {enc} encounter {eid} instance {inst} {result} {(end - start) / 1000:.1f} s")
            members = {g for (g,) in db.execute("select guid from encounter_player where encounter=?", (enc,))}
            rows = db.execute("select t, guid, subsystem, feature, type, payload from event where run_id=? and t between ? and ? and "
                              "((subsystem='Movement' and feature='owner') or (subsystem='Combat' and feature='encounter' and type='move') "
                              "or (subsystem='Combat' and feature='timeline' and type in ('kick_step_in','kick_engage')) "
                              "or (subsystem='Combat' and feature='rotation' and type='cast')) order by t",
                              (run, start, end)).fetchall()
            refused = collections.Counter()
            claims = collections.Counter()
            recent = collections.defaultdict(list)
            replaced = 0
            first = 0
            last_walk = {}
            by_caller = collections.Counter()
            for t, guid, sub, feat, typ, payload in rows:
                if guid not in members:
                    continue
                p = json.loads(payload)
                if sub == "Movement" and typ == "refused":
                    refused[(p["owner"], p["asker"], p["caller"])] += p.get("count", 1)
                    recent[guid].append((t, "refused:" + p["caller"] + "/" + p["owner"]))
                elif sub == "Movement" and typ == "claim":
                    claims[p["owner"]] += 1
                elif typ in ("kick_step_in", "kick_engage"):
                    recent[guid].append((t, typ))
                elif typ == "cast" and p.get("what") in ("face_hold_end", "start_attack"):
                    recent[guid].append((t, p["what"]))
                elif typ == "move" and p.get("why") == "walk_out":
                    started = guid not in last_walk or t - last_walk[guid] > 2000
                    last_walk[guid] = t
                    if not (p.get("prev_ours") is False and p.get("prev_active_type") == 5):
                        continue
                    if started:
                        first += 1
                        continue
                    replaced += 1
                    near = sorted({k for (tt, k) in recent[guid] if t - 600 <= tt <= t})
                    by_caller[",".join(near) or "none named"] += 1
            print(f"  claims: {dict(claims)}")
            print(f"  refused (owner, asker, caller) -> refusals: " + (", ".join(f"{k}: {v}" for k, v in sorted(refused.items())) or "none"))
            print(f"  walk-out moves that found a chase: {first} at a walk's first order (the chase it starts from), {replaced} mid-walk (a chase installed over the walk-out's own order); events of the bot in the 600 ms before: {dict(by_caller)}")


if __name__ == "__main__":
    main()
