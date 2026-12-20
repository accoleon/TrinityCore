#!/usr/bin/env python3
"""Extract our +24 parties' damage, casts, swings and tracked auras from route pull 1 to the first wipe.

Usage: extract_by.py DB LABEL OUT.json [RUN_ID,...]

i1903by: extract_ours.py of i1903-audit24 plus the damage rows' crit flag (row field 4 = "crit"/"hit"), the tracked aura
rows (Combat.metrics.aura, Bot.EventLog.TrackedAuras) per player, and the first gather's stand time (chain 12 'stand')

Per +24 party (Group.run.keystone result=running, level 24): window = key start (running.t - elapsed_ms) to the
party's first Group.wipe detected, else the first route pull with pull_n > 10, else the run's last event of the party.
Rows: Combat.damage.done (target_entry > 0; a pet/guardian row keeps source_entry), casts (rotation cast_verified,
cast_unverified minus the not-cast reasons, heal.cast for a spell with no verifier row), white swings (outcome),
and per-bot segment combat_ms inside the window.
"""
import json, sqlite3, sys
from collections import defaultdict

db, label, out = sys.argv[1], sys.argv[2], sys.argv[3]
RUNS = {int(x) for x in sys.argv[4].split(",")} if len(sys.argv) > 4 else None
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
q = con.execute

SPEC = {10: "Monk-Brewmaster", 7: "Shaman-Restoration", 1: "Warrior-Arms", 11: "Druid-Feral", 4: "Rogue-Outlaw"}
NOT_CAST = ("cancelled_by_core", "dropped_unchecked_bot_stopped", "dropped_unchecked_queue_full", "failed_cast_end",
            "target_gone")

parties = []
for run_id, grp, t, el, lvl in q("""select run_id, json_extract(payload,'$.group'), t, json_extract(payload,'$.elapsed_ms'),
        json_extract(payload,'$.level') from event where feature='run' and type='keystone'
        and json_extract(payload,'$.result')='running'"""):
    if lvl != 24 or (RUNS and run_id not in RUNS):
        continue
    start = t - el
    guids = [g for (g,) in q("""select distinct guid from event where run_id=? and feature='run' and type='enter'
        and json_extract(payload,'$.group')=? and guid is not null""", (run_id, grp))]
    if len(guids) != 5:
        print("skip", run_id, grp, guids, file=sys.stderr)
        continue
    names = {g: n for g, n, c in q(f"select guid,name,class from bot where guid in ({','.join(map(str, guids))})")}
    classes = {g: c for g, n, c in q(f"select guid,name,class from bot where guid in ({','.join(map(str, guids))})")}
    tank = next((n for n in names.values() if n.startswith("Viadok")), names[guids[0]])
    suffix = tank[len("Viadok"):] if tank.startswith("Viadok") else tank[-1]
    wipe = q("""select min(t) from event where run_id=? and feature='wipe' and type='wipe'
        and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='detected' and t>=?""",
             (run_id, grp, start)).fetchone()[0]
    p11 = q("""select min(t) from event where run_id=? and feature='pull' and type='pull'
        and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='pulling'
        and json_extract(payload,'$.pull_n')>10 and t>=?""", (run_id, grp, start)).fetchone()[0]
    last = q(f"select max(t) from event where run_id=? and guid in ({','.join(map(str, guids))})", (run_id,)).fetchone()[0]
    if wipe:
        end, why = wipe, "first wipe"
    elif p11:
        end, why = p11, "route pull 11 begins"
    else:
        end, why = last, "last event"
    pulls = [r[0] for r in q("""select distinct json_extract(payload,'$.pull_n') from event where run_id=? and
        feature='pull' and type='pull' and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='pulling'
        and t between ? and ?""", (run_id, grp, start, end))]
    chain21 = q("""select min(t) from event where run_id=? and feature='pull' and type='chain'
        and json_extract(payload,'$.group')=? and json_extract(payload,'$.chain')=21""", (run_id, grp)).fetchone()[0]
    stand = q("""select min(t) from event where run_id=? and type='chain' and json_extract(payload,'$.chain')=12
        and json_extract(payload,'$.result')='stand' and guid in (%s) and t>=?""" % ",".join(map(str, guids)),
               (run_id, start)).fetchone()[0]
    party = {"db": label, "stand_s": (stand - start) / 1000 if stand else None, "run": run_id, "group": grp, "suffix": suffix, "start": start, "end": end, "end_why": why,
             "pulls": sorted(p for p in pulls if p is not None), "chain21_s": (chain21 - start) / 1000 if chain21 else None,
             "players": {}}
    for g in guids:
        dmg = []
        for t, p in q("""select t, payload from event where guid=? and run_id=? and subsystem='Combat' and feature='damage'
                and type='done' and t between ? and ?""", (g, run_id, start, end)):
            d = json.loads(p)
            if not d.get("target_entry"):
                continue
            dmg.append([(t - start) / 1000, d["spell"], d["amount"], d.get("source_entry", 0) or 0,
                        "crit" if d.get("crit") else "hit", d.get("target_guid", "")])
        casts = []
        verified_spells = set()
        for t, typ, p in q("""select t, type, payload from event where guid=? and run_id=? and subsystem='Combat'
                and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?""",
                           (g, run_id, start, end)):
            d = json.loads(p)
            verified_spells.add(d["spell"])
            if typ == "cast_unverified" and d.get("why") in NOT_CAST:
                continue
            casts.append([(t - start) / 1000, d["spell"]])
        for t, p in q("""select t, payload from event where guid=? and run_id=? and subsystem='Combat'
                and feature='heal' and type='cast' and t between ? and ?""", (g, run_id, start, end)):
            d = json.loads(p)
            if d["spell"] not in verified_spells:
                casts.append([(t - start) / 1000, d["spell"]])
        white = defaultdict(lambda: defaultdict(int))
        for p, in q("""select payload from event where guid=? and run_id=? and subsystem='Combat' and feature='damage'
                and type='white' and t between ? and ?""", (g, run_id, start, end)):
            d = json.loads(p)
            white[d.get("hand", "main")][d.get("outcome", "?")] += 1
        auras = []
        for t, p in q("""select t, payload from event where guid=? and run_id=? and subsystem='Combat' and feature='metrics'
                and type='aura' and t between ? and ?""", (g, run_id, start - 600000, end)):
            d = json.loads(p)
            if d.get("tracked"):
                auras.append([(t - start) / 1000, d["spell"], d["what"], d.get("stacks", 1), d.get("remaining_ms", -1)])
        combat_ms = q("""select sum(combat_ms), sum(dead_ms) from segment where guid=? and run_id=? and opened_ms>=? and ended_ms<=?""",
                      (g, run_id, start, end)).fetchone()
        deaths = q("""select count(*) from event where guid=? and run_id=? and feature='death' and type='died'
                and t between ? and ?""", (g, run_id, start, end)).fetchone()[0]
        party["players"][SPEC[classes[g]]] = {"guid": g, "name": names[g], "damage": dmg, "casts": casts,
                                             "white": {k: dict(v) for k, v in white.items()},
                                             "has_crit": True, "auras": auras,
                                             "seg_combat_s": (combat_ms[0] or 0) / 1000, "seg_dead_s": (combat_ms[1] or 0) / 1000,
                                             "deaths": deaths}
    parties.append(party)
    print(label, run_id, suffix, f"{(end-start)/1000:.0f}s", why, "pulls", party["pulls"][-1:] if party["pulls"] else None,
          "chain21", party["chain21_s"], file=sys.stderr)
json.dump(parties, open(out, "w"))
