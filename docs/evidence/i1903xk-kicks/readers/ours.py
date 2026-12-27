"""ours.py ARCHIVE [full]: per play every cast of a Stormbound Mystic 245139 in the archive: ended by whose interrupt, stop, death, or completed; per completed Arc Lightning what every member's interrupt and stops did in its cast."""
from common import *
import collections
ARC, BOLT = 1297778, 1246687; NAME = {ARC: "Arc", BOLT: "Bolt"}
NAMES = dict(c.execute("select guid,name from bot"))
FULL = "full" in sys.argv; UNTIL = float(os.environ.get("UNTIL", "1e9"))
tot = collections.Counter(); ats = collections.defaultdict(list); times = []; own = collections.Counter()
INST = {(KEYS[k][1], g): KEYS[k][2] for k, g in c.execute("select keystone_run,guid from keystone_member") if k in KEYS}
EV = collections.defaultdict(list);
for run, t, ty, g, p in c.execute("select run_id,t,type,guid,payload from event_row where type in ('enemy_cast','enemy_cast_begin','enemy_cast_end','interrupt_outcome','stop_order','stop_cast','stop_dropped','kick_unassigned','kick_refused','kick_blocked','order','expected_kick') order by t,id"):
    q = json.loads(p); q["_g"] = g
    if ty == "order" and q.get("kind") != "kick": continue
    i = q.get("instance_id") or INST.get((run, g)); EV[run, i].append((t, ty, q))
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    ev = [x for x in EV[run, inst] if s <= x[0] <= e]
    begins = [(t, p) for t, ty, p in ev if ty == "enemy_cast_begin" and p["caster_entry"] == 245139 and p["spell"] in NAME]
    if not begins: continue
    comb = c.execute("select u.low,b.begin_ms,b.end_ms,b.end_by from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.entry=245139 and b.begin_ms>=? order by 2", (run, inst, s)).fetchall()
    line = []; n = collections.Counter()
    for t, p in begins:
        cid, g, sp = p["cast_id"], p["caster_guid"], p["spell"]
        fin = next((x for x, ty, q in ev if ty == "enemy_cast" and q["cast_id"] == cid and q["caster_guid"] == g and q["spell"] == sp and x >= t), None)
        end = next(((x, q) for x, ty, q in ev if ty == "enemy_cast_end" and q["cast_id"] == cid and q["caster_guid"] == g and x >= t), None)
        cut = next(((x, q) for x, ty, q in ev if ty == "interrupt_outcome" and q["cast"] == cid and q["victim_guid"] == g and q["result"] == "interrupted"), None)
        others = sum(1 for o, a, z, _ in comb if o != g and a <= t and (z or e) >= t)
        if cut: how, sec = "interrupted", (cut[0] - t) / 1000
        elif fin: how, sec = "completed", (fin - t) / 1000
        elif end: how, sec = ("died" if end[1]["dead"] else "stopped"), (end[0] - t) / 1000
        else: how, sec = "open", None
        n[NAME[sp], how] += 1; tot[min(others, 2), NAME[sp], how] += 1
        if sec is not None: ats[NAME[sp], how].append(sec)
        line.append((sec_ := (t - s) / 1000, g, NAME[sp], how, sec, others, cid))
    print(f"== {l} run {run} {route} +{lvl}", {" ".join(a): b for a, b in sorted(n.items())}, "Mystics", [(g, round((a - s) / 1000, 1), round((z - s) / 1000, 1) if z else None, by) for g, a, z, by in comb])
    for t, g, nm, how, sec, others, cid in line:
        if FULL or (nm == "Arc" and how == "completed"):
            print(f"   {t:.1f} {g} {nm} {how} {'' if sec is None else '%.2f' % sec} others {others} cast {cid}")
            if nm == "Arc" and how == "completed":
                for x, ty, q in ev:
                    if s + t * 1000 - 300 <= x <= s + t * 1000 + 2700 and (ty in ("kick_unassigned", "kick_refused", "kick_blocked", "stop_order", "stop_cast", "interrupt_outcome") or (ty == "order" and q.get("kind") == "kick" and q["state"] in ("issued", "refused", "cancelled", "missed", "landed"))):
                        print(f"        {(x - s) / 1000:.2f} {ty}", {a: b for a, b in q.items() if a in ("bot", "spell", "state", "reason", "why", "caster_guid", "cast_id", "victim_guid", "result", "kick_spell", "left_ms", "end_in_ms", "cost", "casts", "step_in")}, NAMES.get(q["_g"], ""))
print("all (other Mystics fighting, spell, end)"); [print("  ", *a, b) for a, b in sorted(tot.items())]
q = lambda v, p: sorted(v)[min(len(v) - 1, int(len(v) * p))]
for a, v in sorted(ats.items()): print(a, "n", len(v), "second p10 %.2f median %.2f p90 %.2f" % (q(v, .1), q(v, .5), q(v, .9)))
