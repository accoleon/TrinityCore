#!/usr/bin/env python3
"""Battle res per encounter pull, from a slice's bot event log (read-only).

For each pull: every in-combat resurrection cast (`Combat.rotation.resurrect what=raised in_combat=true`) by a member of
the pull, its target's role, the time from the target's death, the resurrect answers (accepted / declined), the
encounter's allowance (1 charge at the pull plus one each 90 min / players), and the controller's battle_res orders
(`Group.controller.order kind=battle_res`) with their acks. `priority_violation` counts casts at a damage dealer while a
tank or healer of the pull lay dead and was not raised and had no hold row for a hazard.

usage: bres.py <bots-events.sqlite> [encounter ids...]
"""
import json
import sqlite3
import sys


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    wanted = {int(x) for x in sys.argv[2:]}
    encounters = db.execute("select id, name, opened_ms, ended_ms, result, group_size from encounter order by id").fetchall()
    total = {}
    for enc_id, name, opened, ended, result, size in encounters:
        if wanted and enc_id not in wanted:
            continue
        players = {g: (n, r) for g, n, r in db.execute("select guid, name, role from encounter_player where encounter=?", (enc_id,))}
        by_name = {n: g for g, (n, r) in players.items()}
        guids = ",".join(str(g) for g in players) or "0"
        rows = db.execute(f"select t, guid, type, feature, payload from event where guid in ({guids}) and t between ? and ? "
                          "and type in ('resurrect','resurrection_answer','died','revived','order','battle_res_hold') order by t",
                          (opened, ended + 20000)).fetchall()
        dead_since = {}
        casts = []
        answers = {"accepted": 0, "declined": 0}
        orders = {}
        holds = []
        deaths = 0
        violations = 0
        for t, guid, typ, feature, payload in rows:
            p = json.loads(payload)
            if typ == "died" and t <= ended:
                dead_since[guid] = t
                deaths += 1
            elif typ == "revived":
                dead_since.pop(guid, None)
            elif typ == "battle_res_hold":
                holds.append((t - opened, p.get("target"), p.get("target_role"), p.get("reason")))
            elif typ == "resurrect" and p.get("what") == "raised" and p.get("in_combat") and t <= ended:
                target = by_name.get(p.get("target"))
                role = players.get(target, ("?", "?"))[1]
                since = dead_since.get(target)
                waiting = [players[g][1] for g, s in dead_since.items() if g != target and s <= t]
                held_hazard = {h[1] for h in holds if h[3] == "hazard"}
                if role == "dps" and any(players[g][1] in ("tank", "healer") and players[g][0] not in held_hazard
                                         for g, s in dead_since.items() if g != target and s <= t):
                    violations += 1
                casts.append((round((t - opened) / 1000, 1), players.get(guid, ("?",))[0], p.get("target"), role,
                              round((t - since) / 1000, 1) if since else None, p.get("spell"), p.get("order_id", 0),
                              "+".join(sorted(waiting))))
            elif typ == "resurrection_answer" and p.get("battle_res") is not False and t <= ended + 20000:
                if p.get("what") in answers and p.get("battle_res", True):
                    answers[p["what"]] += 1
            elif typ == "order" and p.get("kind") == "battle_res":
                o = orders.setdefault(p["order_id"], {"states": [], "target": p.get("target"), "role": p.get("target_role"),
                                                      "raiser": p.get("bot"), "raiser_role": p.get("raiser_role")})
                o["states"].append(p.get("state") + (f"({p['reason']})" if p.get("reason") else ""))
                if p.get("state") == "issued":
                    o["dead_for_ms"] = p.get("dead_for_ms")
                    o["charges"] = p.get("charges")
                    o["in_flight"] = p.get("in_flight")
        duration = (ended - opened) / 1000
        interval = 90 * 60 / max(size, 1)
        allowance = 1 + int(duration // interval)
        acked = sum(1 for o in orders.values() if any(s.startswith(("accepted", "refused")) for s in o["states"]))
        issued = sum(1 for o in orders.values() if any(s.startswith("issued") for s in o["states"]))
        print(f"== pull {enc_id} {name} {result} {duration:.0f}s deaths={deaths} in_combat_casts={len(casts)} "
              f"accepted={answers['accepted']} declined={answers['declined']} allowance={allowance} "
              f"over_allowance={max(0, len(casts) - allowance)} priority_violation={violations} "
              f"orders={len(orders)} issued={issued} acked={acked}")
        for c in casts:
            print(f"  cast t={c[0]}s raiser={c[1]} target={c[2]} role={c[3]} dead_for={c[4]}s spell={c[5]} order={c[6]} "
                  f"others_dead={c[7] or '-'}")
        for oid, o in sorted(orders.items()):
            print(f"  order {oid} raiser={o['raiser']}({o['raiser_role']}) target={o['target']}({o['role']}) "
                  f"dead_for={o.get('dead_for_ms')}ms charges={o.get('charges')} in_flight={o.get('in_flight')} "
                  f"states={'>'.join(o['states'])}")
        for h in holds:
            print(f"  hold t={h[0] / 1000:.1f}s target={h[1]}({h[2]}) reason={h[3]}")
        for key, value in (("pulls", 1), ("deaths", deaths), ("casts", len(casts)), ("accepted", answers["accepted"]),
                           ("declined", answers["declined"]), ("over_allowance", max(0, len(casts) - allowance)),
                           ("priority_violation", violations), ("orders", len(orders)), ("acked", acked)):
            total[key] = total.get(key, 0) + value
    print("== total " + " ".join(f"{k}={v}" for k, v in total.items()))


if __name__ == "__main__":
    main()
