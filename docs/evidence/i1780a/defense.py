#!/usr/bin/env python3
"""Personal defensive orders per encounter pull, from a slice's bot event log (read-only).

Per pull: the controller's defensive orders (`Group.controller.order kind=defensive`, not `own`): issued, acknowledged
(accepted or refused), fired, landed, expired, cancelled, fired before the hit landed (`fired_lead_ms` >= 0); the
predicted hits (`Group.controller.defensive_hit`): how many, how many had an order, the member's lowest health in the
hit's watch; the `self_deadly` rows' own casts (`own` records). And, for both sides alike, the member's health after
each hit of the driver spells (`Combat.damage.taken` rows of those spells: `hp` / `max_hp` after the hit), so a pull with
no orders is measured the same way: hits, median and lowest health after a hit, hits leaving < 20 %, deaths to them.

usage: defense.py <bots-events.sqlite> --spells S[,S...] [encounter ids...]
       (--spells: the driver spells; default: every driver spell of the defensive_hit rows in the pulls given)
"""
import json
import sqlite3
import statistics
import sys


def main():
    args = sys.argv[1:]
    spells = None
    if "--spells" in args:
        i = args.index("--spells")
        spells = {int(x) for x in args[i + 1].split(",") if x}
        del args[i:i + 2]
    db = sqlite3.connect(f"file:{args[0]}?mode=ro", uri=True)
    wanted = [int(x) for x in args[1:]]
    encounters = db.execute("select id, name, opened_ms, ended_ms, result from encounter order by id").fetchall()
    encounters = [e for e in encounters if not wanted or e[0] in wanted]

    per = {}
    driver_spells = set()
    for enc_id, name, opened, ended, result in encounters:
        players = {g for (g,) in db.execute("select guid from encounter_player where encounter=?", (enc_id,))}
        guids = ",".join(str(g) for g in players) or "0"
        orders, hits, own = {}, [], 0
        for t, typ, payload in db.execute(f"select t, type, payload from event where guid in ({guids}) and t between ? and ? "
                                          "and type in ('order','defensive_hit') order by t", (opened, ended + 5000)):
            p = json.loads(payload)
            if typ == "order" and p.get("kind") == "defensive":
                if p.get("reason") == "own":
                    if p.get("state") in ("fired", "landed"):
                        own += 1
                    continue
                o = orders.setdefault(p["order_id"], {"states": set(), "lead": None, "spell": p.get("spell"), "driver": p.get("driver_spell")})
                o["states"].add(p.get("state"))
                if p.get("state") in ("fired", "landed") and p.get("fired_lead_ms") is not None:
                    o["lead"] = p.get("fired_lead_ms")
                driver_spells.add(p.get("driver_spell"))
            elif typ == "defensive_hit":
                hits.append(p)
                driver_spells.add(p.get("driver_spell"))
        per[enc_id] = (name, result, opened, ended, players, orders, hits, own)

    spells = spells if spells is not None else {s for s in driver_spells if s}
    print(f"driver spells measured: {sorted(spells)}")
    total = {}
    for enc_id, (name, result, opened, ended, players, orders, hits, own) in per.items():
        guids = ",".join(str(g) for g in players) or "0"
        after_hit = []
        deaths = 0
        for (payload,) in db.execute(f"select payload from event where guid in ({guids}) and t between ? and ? and type='taken' "
                                     "and feature='damage'", (opened, ended)):
            p = json.loads(payload)
            if p.get("spell") not in spells or not p.get("max_hp"):
                continue
            after_hit.append(100.0 * p.get("hp", 0) / p["max_hp"])
            deaths += 1 if p.get("killed") else 0
        n = len(orders)
        acked = sum(1 for o in orders.values() if o["states"] & {"accepted", "refused"})
        fired = sum(1 for o in orders.values() if o["states"] & {"fired", "landed"})
        on_time = sum(1 for o in orders.values() if o["lead"] is not None and o["lead"] >= 0)
        refused = sum(1 for o in orders.values() if "refused" in o["states"])
        expired = sum(1 for o in orders.values() if "expired" in o["states"])
        cancelled = sum(1 for o in orders.values() if "cancelled" in o["states"])
        with_order = sum(1 for h in hits if h.get("orders"))
        lowest = [h.get("lowest_pct", 100.0) for h in hits]
        print(f"== pull {enc_id} {name} {result} orders={n} acked={acked} refused={refused} fired={fired} on_time={on_time} "
              f"expired={expired} cancelled={cancelled} own_row_casts={own} predicted_hits={len(hits)} hits_with_order={with_order} "
              f"hit_lowest_median={statistics.median(lowest) if lowest else '-'} hit_deaths={sum(1 for h in hits if h.get('died'))} "
              f"| damage_rows={len(after_hit)} hp_after_median={round(statistics.median(after_hit), 1) if after_hit else '-'} "
              f"hp_after_min={round(min(after_hit), 1) if after_hit else '-'} below20={sum(1 for x in after_hit if x < 20)} "
              f"killed_by={deaths}")
        for h in hits:
            print(f"  hit member={h.get('member')} driver={h.get('driver_spell')} projected={h.get('projected_pct', 0):.1f} "
                  f"lowest={h.get('lowest_pct', 0):.1f} died={h.get('died')} covered={h.get('covered')} own_standing={h.get('own_standing')} "
                  f"no_defensive={h.get('no_defensive')} order={h.get('order_id')} {h.get('order_state')}({h.get('order_reason')}) "
                  f"spell={h.get('spell')} fired_lead_ms={h.get('fired_lead_ms')} predicted_for_ms={h.get('predicted_for_ms')}")
        for key, value in (("pulls", 1), ("orders", n), ("acked", acked), ("fired", fired), ("on_time", on_time),
                           ("refused", refused), ("expired", expired), ("cancelled", cancelled), ("own_row_casts", own),
                           ("predicted_hits", len(hits)), ("damage_rows", len(after_hit)),
                           ("below20", sum(1 for x in after_hit if x < 20)), ("killed_by", deaths)):
            total[key] = total.get(key, 0) + value
    print("== total " + " ".join(f"{k}={v}" for k, v in total.items()))


if __name__ == "__main__":
    main()
