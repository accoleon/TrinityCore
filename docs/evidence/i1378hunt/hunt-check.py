#!/usr/bin/env python3
"""Per bot, one Prey hunt: how far it went from the crystal after its first arrival, objects skipped, enemies given up as
unreachable, deaths in and out of combat, pool damage, liquid step-outs out of combat, and how often the grind spot changed
between two fights or used objects.  usage: hunt-check.py <bots-events.sqlite> <quest> <bot>..."""
import collections, json, math, sqlite3, sys
POOL = 1297422
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True)
quest = int(sys.argv[2])
total = collections.Counter()
for name in sys.argv[3:]:
    guid = db.execute("select guid from bot where name=?", (name,)).fetchone()[0]
    ev = [(t, k, json.loads(p), x, y) for t, k, p, x, y in db.execute(
        "select t, subsystem||'.'||feature||'.'||type, payload, x, y from event where guid=? order by t, id", (guid,))]
    begin = next(e[0] for e in ev if e[1] == "Prey.hunt.start" and e[2]["quest"] == quest)
    end = max([e[0] for e in ev if e[1] == "Prey.hunt.end" and e[2]["quest"] == quest] or [ev[-1][0]])
    ev = [e for e in ev if begin <= e[0] <= end]
    phase = lambda what, why: [e for e in ev if e[1] == "Prey.phase.end" and e[2]["phase"] == what and e[2]["why"] == why]
    crystal = phase("to_crystal", "arrived")
    arrived = phase("to_zone", "arrived")
    slain = phase("fight", "stage_slain")
    far = 0
    if crystal and arrived:
        cx, cy = crystal[-1][3], crystal[-1][4]
        last = slain[-1][0] if slain else end
        dead = [(e[0], next((r[0] for r in ev if r[1] == "Combat.death.revived" and r[0] > e[0]), e[0])) for e in ev if e[1] == "Combat.death.died"]
        far = max(math.hypot(e[3] - cx, e[4] - cy) for e in ev if arrived[0][0] <= e[0] <= last and e[3] is not None
            and not any(a <= e[0] <= b for a, b in dead))
    count = collections.Counter()
    count["skipped, 0 uses"] = sum(e[1] == "Prey.object.skipped" and not e[2]["uses"] for e in ev)
    count["skipped, used"] = sum(e[1] == "Prey.object.skipped" and e[2]["uses"] > 0 for e in ev)
    count["unreachable"] = sum(e[1] == "Combat.target.unreachable" for e in ev)
    for e in ev:
        if e[1] == "Combat.death.died":
            count["deaths in combat" if e[2]["attackers"] else "deaths out of combat"] += 1
        elif e[1] == "Hazard.liquid.step_out" and not e[2]["combat"]:
            count["step-outs out of combat"] += 1
        elif e[1] == "Combat.damage.taken" and e[2]["spell"] == POOL:
            count["pool hits"] += e[2]["health_removed"] > 0
        elif e[1] == "Prey.spot.enemies":
            count["spots"] += 1
    changes = most = 0
    for e in ev:
        if e[1] == "Prey.spot.enemies":
            changes += 1
            most = max(most, changes)
        elif e[1] in ("Combat.rotation.fight_end", "Prey.object.use"):
            changes = 0
    print("%-9s farthest %3.0f yd, spot changes between two fights or objects %d, %s" % (name, far, most,
        ", ".join("%s %d" % (k, v) for k, v in sorted(count.items()) if v) or "nothing else"))
    total.update(count)
print("all      ", ", ".join("%s %d" % (k, v) for k, v in sorted(total.items()) if v))
