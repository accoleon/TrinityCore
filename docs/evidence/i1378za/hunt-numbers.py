#!/usr/bin/env python3
"""Per bot, one Prey hunt (accepted to turned in): time, phase `hunting`, longest standstill in it, kills, ambushes, deaths.
usage: hunt-numbers.py <bots-events.sqlite> <quest> <bot>..."""
import json, sqlite3, sys
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True)
quest = int(sys.argv[2])
for name in sys.argv[3:]:
    row = db.execute("select guid from bot where name=?", (name,)).fetchone()
    if not row:
        print(name, "no events"); continue
    g = row[0]
    ev = [(t, "%s.%s.%s" % (s, f, ty), json.loads(p), x, y) for t, s, f, ty, p, x, y in db.execute(
        "select t,subsystem,feature,type,payload,x,y from event where guid=? order by t,id", (g,))]
    acc = [e[0] for e in ev if e[1] == "Prey.hunt.accepted" and e[2].get("quest") == quest]
    if not acc:
        acc = [e[0] for e in ev if e[1] == "Prey.hunt.start" and e[2].get("quest") == quest]
    if not acc:
        print(name, "no hunt"); continue
    start = acc[0]
    ends = [e for e in ev if e[1] == "Prey.hunt.end" and e[2].get("quest") == quest and e[0] > start]
    end = ends[0][0] if ends else ev[-1][0]
    # `hunting` windows from the phase end rows
    wins = [(e[0] - e[2]["ms"], e[0]) for e in ev if e[1] == "Prey.phase.end" and e[2].get("phase") == "hunting" and start <= e[0] <= end + 1]
    # a standstill: consecutive segments that walk nothing (odometer under 3 yd) and are neither combat, cast nor rest
    best = 0; stands = []
    for a, b in wins:
        run = None
        for o, c, act, odo in db.execute("select opened_ms, ended_ms, activity, odometer_yd from segment where guid=? and ended_ms>? and opened_ms<? order by opened_ms", (g, a, b)):
            o, c = max(o, a), min(c, b)
            if act == "standing" and (odo or 0) < 3:
                run = [run[0], c] if run else [o, c]
                continue
            if run: stands.append((run[1] - run[0]) / 1000); run = None
        if run: stands.append((run[1] - run[0]) / 1000)
    stands.sort(reverse=True)
    inwin = [e for e in ev if start <= e[0] <= end]
    count = {}
    for e in inwin:
        if e[1].startswith(("Prey.", "Combat.death", "Combat.kill", "Pool.death")) or "death" in e[1] or "kill" in e[1] or "died" in e[1]:
            count[e[1]] = count.get(e[1], 0) + 1
    seg = db.execute("select sum(dead_ms),sum(combat_ms),sum(rest_ms),sum(walking_ms),sum(transit_ms),sum(standing_ms) from segment where guid=? and opened_ms>=? and ended_ms<=?", (g, start, end)).fetchone()
    print("%s quest %d: %s, hunt %.0f s, hunting phase %.0f s, stands over 5 s: %s, longest %.1f s" % (
        name, quest, ends[0][2].get("result") if ends else "NOT ENDED", (end - start) / 1000, sum(b - a for a, b in wins) / 1000,
        ["%.0f" % s for s in stands if s > 5], stands[0] if stands else 0))
    print("   dead/combat/rest/walking/transit/standing s:", ["%.0f" % ((v or 0) / 1000) for v in seg])
    print("   end row:", json.dumps(ends[0][2]) if ends else "-")
    print("   counts:", count)
    fights = [e[2] for e in inwin if e[1] == "Combat.rotation.fight_end"]
    print("   fights:", len(fights), json.dumps(fights)[:600])
