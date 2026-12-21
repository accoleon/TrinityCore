#!/usr/bin/env python3
"""Our +24 parties' Brewmaster through a chained gather (chain 12 = the first gather, chain 21 = route pull 10's), from the
chain's `begin` row to its `stand` row (+ PAD s each side): every tank cast with its target and source (rotation with
the rule line when cast moving, cooldown, walk movement ability, the gather's draw / ring / tag rows, kick, item), the
tank's positions, swings and damage taken, absorbs and Stagger, heals on the tank by caster, the tank's damage on each
creature, the members' damage on creatures, the creatures' hits on every other member and the healer's heals on the
tank in the 3 s before each.

Usage: ours_tank.py DB LABEL OUT.json RUN[,RUN...] [CHAIN=12]   (times: seconds from the chain's begin)"""
import json, sqlite3, sys
from collections import defaultdict

db, label, out = sys.argv[1], sys.argv[2], sys.argv[3]
runs = {int(x) for x in sys.argv[4].split(",")}
CHAIN = int(sys.argv[5]) if len(sys.argv) > 5 else 12
PAD = 3.0
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
q = con.execute
SPEC = {10: "Brewmaster", 7: "Restoration", 1: "Arms", 11: "Feral", 4: "Outlaw"}
NOT_CAST = ("cancelled_by_core", "dropped_unchecked_bot_stopped", "dropped_unchecked_queue_full", "failed_cast_end",
            "target_gone")
KICK = 116705
parties = []
for run_id, grp, t, el in q("""select run_id, json_extract(payload,'$.group'), t, json_extract(payload,'$.elapsed_ms')
        from event where feature='run' and type='keystone' and json_extract(payload,'$.result')='running'
        and json_extract(payload,'$.level')=24""").fetchall():
    if run_id not in runs:
        continue
    start = t - el
    guids = [g for (g,) in q("""select distinct guid from event where run_id=? and feature='run' and type='enter'
        and json_extract(payload,'$.group')=? and guid is not null""", (run_id, grp))]
    if len(guids) != 5:
        continue
    info = {g: (n, SPEC.get(c, "?")) for g, n, c in q(f"select guid,name,class from bot where guid in ({','.join(map(str, guids))})")}
    tank = next(g for g in guids if info[g][1] == "Brewmaster")
    healer = next((g for g in guids if info[g][1] == "Restoration"), None)
    tname = info[tank][0]
    rows = q("""select t, payload from event where run_id=? and guid=? and feature='pull' and type='chain' and t>=? order by t""",
             (run_id, tank, start)).fetchall()
    chain = [(ct, json.loads(p)) for ct, p in rows]
    beg = next((ct for ct, d in chain if d.get("chain") == CHAIN and d.get("result") == "begin"), None)
    st = next((ct for ct, d in chain if d.get("chain") == CHAIN and d.get("result") == "stand" and beg and ct >= beg), None)
    if not beg:
        continue
    wipe = q("""select min(t) from event where run_id=? and feature='wipe' and type='wipe' and json_extract(payload,'$.group')=?
        and json_extract(payload,'$.result')='detected' and t>=?""", (run_id, grp, beg)).fetchone()[0]
    death = q("""select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?""",
              (run_id, tank, beg)).fetchone()[0]
    end = st if st else min(x for x in (wipe, death, beg + 60000) if x)
    lo, hi = beg - int(PAD * 1000), end + int(PAD * 1000)
    S = lambda x: round((x - beg) / 1000, 3)
    party = {"db": label, "run": run_id, "suffix": tname[len("Viadok"):], "begin_key_s": (beg - start) / 1000,
             "stand": S(st) if st else None, "end": S(end), "wipe": S(wipe) if wipe else None,
             "tank_death": S(death) if death else None, "chain": [], "casts": [], "pos": [], "taken": [], "tank_dmg": [],
             "heals_on_tank": [], "member_dmg": [], "member_taken": [], "names": {str(g): info[g] for g in guids}}
    for ct, d in chain:
        if lo <= ct <= hi and d.get("result") != "target":
            party["chain"].append([S(ct), d.get("result"), {k: d.get(k) for k in ("spell", "entry", "name", "distance", "near",
                                   "cast_result", "leg", "tank_hp_pct", "fighting", "far_yd", "tags", "tagger", "unheld")
                                   if k in d}])
            if d.get("result") in ("draw", "tag_cast", "ring") and d.get("cast_result", 0) == 0:
                party["casts"].append([S(ct), d.get("spell") or 116844, "chain_" + d["result"], d.get("name", "")])
    for et, sub, feat, typ, x, y, p in q("""select t, subsystem, feature, type, x, y, payload from event where guid=? and run_id=?
            and t between ? and ? order by t""", (tank, run_id, lo, hi)):
        s = S(et)
        if x is not None and (not party["pos"] or s - party["pos"][-1][0] >= 0.25):
            party["pos"].append([s, round(x, 2), round(y, 2)])
        if not p.startswith("{"):
            continue
        d = json.loads(p)
        if feat == "rotation" and typ in ("cast_verified", "cast_unverified"):
            if typ == "cast_unverified" and d.get("why") in NOT_CAST:
                continue
            # cast_verified is written when the cast is verified, `read_ms` after the cast
            party["casts"].append([round(s - (d.get("read_ms") or 0) / 1000, 3) if typ == "cast_verified" and (d.get("read_ms") or 0) < 5000
                                   else s, d.get("spell"), "rotation", d.get("target", "")])
        elif feat == "rotation" and typ == "cast" and d.get("what") == "moving_cast":
            party["casts"].append([s, d.get("spell"), "moving_mark", d.get("line")])
        elif feat == "cooldown" and typ == "cast":
            party["casts"].append([s, d.get("spell"), "cooldown", d.get("target_entry")])
        elif feat == "encounter" and typ == "move_ability" and d.get("result") == "ok":
            party["casts"].append([s, d.get("spell"), "walk_" + str(d.get("why")), round(d.get("walk_yd", 0), 1)])
        elif feat == "rotation" and typ == "interrupt" and d.get("what") == "kick":
            party["casts"].append([s, KICK, "kick", d.get("victim_entry")])
        elif feat in ("trinket", "consumable") and typ == "used":
            party["casts"].append([s, d.get("spell") or d.get("item"), feat, ""])
        elif feat == "damage" and typ == "taken":
            party["taken"].append([s, d.get("source_entry") or 0, d.get("source_guid") or "", d.get("source", ""), d.get("spell"),
                                   d.get("outcome"), d.get("damage", 0), d.get("absorbs", ""), d.get("staggered", 0),
                                   d.get("front"), d.get("hp"), d.get("max_hp")])
        elif feat == "damage" and typ == "done" and d.get("target_entry"):
            party["tank_dmg"].append([s, d.get("target_guid"), d.get("target_entry"), d.get("target"), d.get("spell"), d.get("amount", 0)])
    for g in guids:
        for et, p in q("""select t, payload from event where run_id=? and guid=? and feature='heal' and type='done' and t between ? and ?
                and json_extract(payload,'$.target')=?""", (run_id, g, lo, hi, tname)):
            d = json.loads(p)
            party["heals_on_tank"].append([S(et), info[g][1], d.get("spell"), d.get("effective", 0), d.get("absorbed", 0), d.get("overheal", 0)])
        if g == tank:
            continue
        for et, p in q("""select t, payload from event where run_id=? and guid=? and feature='damage' and type in ('done','taken')
                and t between ? and ?""", (run_id, g, lo, hi)):
            d = json.loads(p)
            if "target_entry" in d and d.get("target_entry"):
                party["member_dmg"].append([S(et), info[g][1], d.get("target_guid"), d.get("target_entry"), d.get("spell")])
            elif d.get("source_entry"):
                party["member_taken"].append([S(et), info[g][1], d.get("source_guid"), d.get("source"), d.get("spell"),
                                              d.get("outcome"), d.get("damage", 0)])
    party["casts"].sort(key=lambda r: r[0])
    parties.append(party)
    print(label, run_id, party["suffix"], "stand", party["stand"], "end", party["end"], "death", party["tank_death"], file=sys.stderr)
json.dump(parties, open(out, "w"))
