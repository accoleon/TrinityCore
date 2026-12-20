#!/usr/bin/env python3
"""Our +24 parties (i1903cc copy: movement abilities from encounter/move_ability rows count as casts) around the first gather (chain 12) and route pull 10 (chain 21): damage on creatures, every cast,
the tank's melee swings taken (front flag) and positions, creature casts / kicks / caster guard rows, chain rows.

Usage: ours_extract.py DB LABEL OUT.json RUN[,RUN...]
Times are seconds from the key start (keystone running t - elapsed_ms)."""
import json, sqlite3, sys

db, label, out, runs = sys.argv[1], sys.argv[2], sys.argv[3], {int(x) for x in sys.argv[4].split(",")}
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
q = con.execute
SPEC = {10: "Brewmaster", 7: "Restoration", 1: "Arms", 11: "Feral", 4: "Outlaw"}
KICK = {"Brewmaster": 116705, "Restoration": 57994, "Arms": 6552, "Feral": 106839, "Outlaw": 1766}
NOT_CAST = ("cancelled_by_core", "dropped_unchecked_bot_stopped", "dropped_unchecked_queue_full", "failed_cast_end",
            "target_gone")
parties = []
for run_id, grp, t, el, lvl in q("""select run_id, json_extract(payload,'$.group'), t, json_extract(payload,'$.elapsed_ms'),
        json_extract(payload,'$.level') from event where feature='run' and type='keystone'
        and json_extract(payload,'$.result')='running'"""):
    if lvl != 24 or run_id not in runs:
        continue
    start = t - el
    guids = [g for (g,) in q("""select distinct guid from event where run_id=? and feature='run' and type='enter'
        and json_extract(payload,'$.group')=? and guid is not null""", (run_id, grp))]
    if len(guids) != 5:
        continue
    info = {g: (n, c) for g, n, c in q(f"select guid,name,class from bot where guid in ({','.join(map(str, guids))})")}
    tank = next(g for g in guids if SPEC[info[g][1]] == "Brewmaster")
    suffix = info[tank][0][len("Viadok"):]
    wipe = q("""select min(t) from event where run_id=? and feature='wipe' and type='wipe'
        and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='detected' and t>=?""",
             (run_id, grp, start)).fetchone()[0]
    chain = []
    inst = None
    for ct, cg, p in q("""select t, guid, payload from event where run_id=? and feature='pull' and type='chain'
            and json_extract(payload,'$.group')=? and t>=? order by t""", (run_id, grp, start)):
        d = json.loads(p)
        inst = d.get("instance_id", inst)
        if d.get("result") != "target":
            chain.append([(ct - start) / 1000, info.get(cg, ("?",))[0], d])
    anchors = {}
    for ct, who, d in chain:
        k = (d.get("chain"), d.get("result"))
        if k not in anchors:
            anchors[k] = ct
    a = {"begin12": anchors.get((12, "begin")), "stand12": anchors.get((12, "stand")),
         "begin21": anchors.get((21, "begin")), "stand21": anchors.get((21, "stand"))}
    end_s = ((wipe - start) / 1000) if wipe else None
    wipes = [(w_ - start) / 1000 for (w_,) in q("""select t from event where run_id=? and feature='wipe' and type='wipe'
        and json_extract(payload,'$.group')=? and json_extract(payload,'$.result')='detected' and t>=? order by t""",
        (run_id, grp, start))]
    lo, hi = start, start + 1200000
    party = {"db": label, "run": run_id, "group": grp, "suffix": suffix, "instance": inst, "wipe_s": end_s, "wipes": wipes,
             "anchors": a, "chain": chain, "players": {}, "enemy": []}
    for g in guids:
        spec = SPEC[info[g][1]]
        P = {"guid": g, "name": info[g][0], "damage": [], "casts": [], "taken": [], "pos": [], "facing_cone": [],
             "kicks": [], "deaths": []}
        for et, sub, feat, typ, x, y, p in q("""select t, subsystem, feature, type, x, y, payload from event
                where guid=? and run_id=? and t between ? and ? and feature not in ('heal') order by t""", (g, run_id, lo, hi)):
            s = (et - start) / 1000
            if x is not None and (not P["pos"] or s - P["pos"][-1][0] >= 0.5):
                P["pos"].append([round(s, 2), round(x, 2), round(y, 2)])
            if feat == "damage" and typ == "done":
                d = json.loads(p)
                if d.get("target_entry"):
                    P["damage"].append([round(s, 3), d["spell"], d["amount"], d.get("source_entry", 0) or 0,
                                        d.get("target_guid", ""), d.get("target_entry")])
            elif feat == "rotation" and typ in ("cast_verified", "cast_unverified"):
                d = json.loads(p)
                if typ == "cast_unverified" and d.get("why") in NOT_CAST:
                    continue
                P["casts"].append([round(s, 3), d["spell"], "rotation"])
            elif feat == "rotation" and typ == "lust_order":
                P["casts"].append([round(s, 3), json.loads(p)["spell"], "lust"])
            elif feat == "cooldown" and typ == "cast":
                P["casts"].append([round(s, 3), json.loads(p)["spell"], "cooldown"])
            elif feat == "rotation" and typ == "interrupt":
                d = json.loads(p)
                if d.get("what") == "kick":
                    P["kicks"].append([round(s, 3), d.get("victim_entry"), d.get("victim_guid"), d.get("spell"),
                                       d.get("remaining_ms"), d.get("assigned")])
                    P["casts"].append([round(s, 3), KICK[spec], "kick"])
            elif feat == "encounter" and typ == "move_ability":
                # Movement abilities a walk spends (BotAIEncounterWalk): Roll, Tiger's Lust, Sprint, Stampeding Roar, Heroic Leap...
                d = json.loads(p)
                if d.get("result") == "ok" and d.get("spell"):
                    P["casts"].append([round(s, 3), d["spell"], "move"])
            elif feat in ("trinket", "consumable") and typ == "used":
                d = json.loads(p)
                P["casts"].append([round(s, 3), d.get("spell") or d.get("item"), feat])
            elif feat == "chain" and typ == "chain":
                pass
            elif feat == "damage" and typ == "taken":
                d = json.loads(p)
                if d.get("spell") == 0 and d.get("source_entry"):
                    P["taken"].append([round(s, 3), d["source_entry"], d.get("source_guid"), d["outcome"], d.get("front"),
                                       d.get("original", 0)])
            elif feat == "facing" and typ == "cone":
                d = json.loads(p)
                P["facing_cone"].append([round(s, 3), d["spell"], d["enemies"], d["before"], d["after"], d["turned"]])
            elif feat == "death" and typ == "died":
                P["deaths"].append(round(s, 2))
        for et, p in q("""select t, payload from event where guid=? and run_id=? and feature='heal' and type='cast'
                and t between ? and ?""", (g, run_id, lo, hi)):
            d = json.loads(p)
            P["casts"].append([round((et - start) / 1000, 3), d["spell"], "heal"])
        for ct, who, d in chain:
            if who == info[g][0] and d.get("result") in ("draw", "tag_cast") and d.get("cast_result") == 0:
                P["casts"].append([ct, d.get("spell"), "chain"])
        P["casts"].sort()
        party["players"][spec] = P
    for et, typ, p in q("""select t, type, payload from event where run_id=? and t between ? and ? and
            ((feature='timeline' and type in ('enemy_cast_begin','enemy_cast')) or (feature='controller' and type in
            ('guard_caster','kick_unassigned')) or (feature='rotation' and type='interrupt_outcome'))""", (run_id, lo, hi)):
        d = json.loads(p)
        if typ != "interrupt_outcome" and d.get("instance_id") != inst:
            continue
        if typ == "interrupt_outcome" and not any(1 for P in party["players"].values() if False):
            pass
        party["enemy"].append([round((et - start) / 1000, 3), typ, d])
    # interrupt_outcome rows carry the kicker's guid: keep only this party's
    keep = []
    gs = set(guids)
    for row in party["enemy"]:
        keep.append(row)
    party["enemy"] = keep
    oc = []
    for et, g, p in q(f"""select t, guid, payload from event where run_id=? and t between ? and ? and feature='rotation'
            and type='interrupt_outcome' and guid in ({','.join(map(str, guids))})""", (run_id, lo, hi)):
        oc.append([round((et - start) / 1000, 3), info[g][0], json.loads(p)])
    party["enemy"] = [r for r in party["enemy"] if r[1] != "interrupt_outcome"]
    party["outcomes"] = oc
    parties.append(party)
    print(label, run_id, suffix, a, "wipe", end_s, file=sys.stderr)
json.dump(parties, open(out, "w"))
