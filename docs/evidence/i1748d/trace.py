#!/usr/bin/env python3
"""Trace, per Sentinel of Winter pull of RUN_ID: every Winter's Shroud cast bar (Combat.timeline.entry added
cast_bar) with its kicks, outcomes and Group.controller.order chain on that caster; every wasted kick (an
interrupt_outcome not-casting / not-interruptible with no interrupted row of the same bot at that ms) and every
doubled cast (2+ what=kick rows at one cast_id), each with the kicker's order rows within 1.5 s before it.

usage: trace.py SQLITE RUN_ID
"""
import collections, json, sqlite3, sys

SHROUD = 1235829


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    names = dict(con.execute("select guid, name from bot"))
    encs = con.execute("select id, instance_id, opened_ms, ended_ms from encounter where encounter_id=3208 and run_id=? order by id",
                       (run,)).fetchall()
    for eid, inst, opened, ended in encs:
        players = [r[0] for r in con.execute("select guid from encounter_player where encounter=?", (eid,))]
        enter = con.execute("select min(t), payload from event where run_id=? and subsystem='Group' and feature='run' and type='enter' "
                            "and json_extract(payload,'$.instance_id')=?", (run, inst)).fetchone()
        t0 = enter[0] or opened
        party = int(json.loads(enter[1])["group"].rsplit("-", 1)[1], 16) if enter[1] else -1
        ph = ",".join("?" * len(players))
        rows = con.execute(f"select t, guid, type, payload from event where run_id=? and t between ? and ? and guid in ({ph}) and "
                           f"((subsystem='Combat' and feature='rotation' and type in ('interrupt','interrupt_outcome')) or "
                           f"(subsystem='Group' and feature='controller' and type='order')) order by t, id",
                           (run, t0, ended + 3000, *players)).fetchall()
        ev = [(t, g, typ, json.loads(p)) for t, g, typ, p in rows]
        print(f"== encounter {eid} instance {inst} party {party} pull {(ended - opened) / 1000:.1f} s")
        bars = con.execute("select t, payload from event where run_id=? and t between ? and ? and type='entry' "
                           "and json_extract(payload,'$.state')='added' and json_extract(payload,'$.source')='cast_bar' "
                           "and json_extract(payload,'$.spell')=? and json_extract(payload,'$.party')=? order by t",
                           (run, opened, ended + 3000, SHROUD, party)).fetchall()
        for t, payload in bars:
            p = json.loads(payload)
            caster = p["caster_guid"]
            near = [e for e in ev if t - 9000 <= e[0] <= t + p["land_ms"] + 500 and
                    (e[3].get("caster_guid") == caster or e[3].get("victim_guid") == caster)]
            landed = any(e[2] == "interrupt_outcome" and e[3].get("result") == "interrupted" for e in near)
            print(f"  Winter's Shroud bar at +{(t - opened) / 1000:.1f} s caster {caster} land {p['land_ms']} ms: "
                  f"{'interrupted' if landed else 'NOT interrupted'}")
            for e in near:
                print(f"    +{(e[0] - opened) / 1000:6.2f} {names.get(e[1], e[1])} {e[2]} {json.dumps(e[3])[:260]}")
        landed_at = {(g, t) for t, g, typ, p in ev if typ == "interrupt_outcome" and p.get("result") == "interrupted"}
        for t, g, typ, p in ev:
            if typ == "interrupt_outcome" and p.get("result") != "interrupted" and (g, t) not in landed_at:
                print(f"  wasted at +{(t - opened) / 1000:.2f} s {names.get(g, g)}: {json.dumps(p)}")
                for e in ev:
                    if e[1] == g and t - 1500 <= e[0] <= t + 200 and e[2] != "interrupt_outcome":
                        print(f"    +{(e[0] - opened) / 1000:6.2f} {e[2]} {json.dumps(e[3])[:260]}")
        kicks = collections.defaultdict(list)
        for t, g, typ, p in ev:
            if typ == "interrupt" and p.get("what") == "kick":
                kicks[p.get("cast_id")].append((t, g, p))
        for cast_id, ks in kicks.items():
            if len(ks) >= 2:
                print(f"  doubled cast_id {cast_id}: " + "; ".join(f"+{(t - opened) / 1000:.2f} {names.get(g, g)}" for t, g, _ in ks))
                for e in ev:
                    if e[2] == "order" and e[3].get("cast_id") == cast_id:
                        print(f"    +{(e[0] - opened) / 1000:6.2f} {names.get(e[1], e[1])} order {json.dumps(e[3])[:260]}")


main()
