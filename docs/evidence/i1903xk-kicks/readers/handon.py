"""handon.py ARCHIVE: kick orders on casts of the Stormbound Mystics (WINDOW=1: in the pack's fight): refused by reason, below and above the grave cost, each refusal's next order or stop on the same cast with its delay, or how the cast ended; what a keeper's change says of the grave casts that came."""
from common import *
import collections, statistics
GRAVE = 0.8; n = collections.Counter(); delay = []; keep = collections.Counter(); after = collections.Counter()
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    who_ = {m[1]: g for g, m in MEMBERS.items() if m[0] == k}
    ev = [(t, ty, json.loads(p)) for t, ty, p in c.execute("select t,type,payload from event_row where run_id=? and t between ? and ? and type in ('order','kick_refused','stop_order','kick_keep','enemy_cast','enemy_cast_begin','interrupt_outcome') order by t,id", (run, s, e))]
    why = {p["order_id"]: p["why"] for t, ty, p in ev if ty == "kick_refused"}
    orders = [(t, p) for t, ty, p in ev if ty == "order" and p.get("kind") == "kick" and p["bot"] in who_ and p["caster_entry"] == 245139]
    n["orders issued"] += sum(p["state"] == "issued" for t, p in orders)
    for t, p in orders:
        if p["state"] != "refused": continue
        g = "grave" if p["cost"] >= GRAVE else "lesser"; r = p["reason"] + (" " + why[p["order_id"]] if p["reason"] == "range" and p["order_id"] in why else ""); n[g, r] += 1
        nxt = next(((x, q) for x, q in orders if x >= t and q["order_id"] != p["order_id"] and q["state"] == "issued" and q["caster_guid"] == p["caster_guid"] and (q["cast_id"] == p["cast_id"] or (not p["cast_id"] and x < t + 4000))), None)
        stop = next(((x, q) for x, ty, q in ev if ty == "stop_order" and x >= t and q["instance_id"] == inst and f"{p['caster_guid']}" in q["casts"] and p["cast_id"] and x < t + max(0, p["end_in_ms"])), None)
        first = min([x for x in (nxt, stop) if x], key=lambda x: x[0], default=None)
        done = any(ty == "enemy_cast" and q["cast_id"] == p["cast_id"] and q["caster_guid"] == p["caster_guid"] for x, ty, q in ev if x >= t and p["cast_id"])
        if first: delay.append(first[0] - t)
        after[g, "handed on" if first else "not handed on", "completed" if done else "not completed"] += 1
        if g == "grave": print(l, f"{sec(k, t):.1f} s {p['bot']} {p['spell_name']} cost {p['cost']:.2f} refused {r} left {p['end_in_ms']} ms -> " + (f"{first[1]['bot']} after {first[0] - t} ms" if first else "nobody") + (" completed" if done else ""))
    last = {}
    for t, ty, p in ev:
        if ty == "kick_keep" and p["instance_id"] == inst: last[p["caster_guid"], p["spell"]] = p
        if ty == "enemy_cast_begin" and p.get("instance_id") == inst and p["spell"] == 1297778 and p["caster_entry"] == 245139:
            q = last.get((p["caster_guid"], 1297778)); done = any(y == "enemy_cast" and z["cast_id"] == p["cast_id"] and z["caster_guid"] == p["caster_guid"] for x, y, z in ev if x >= t)
            keep[("no row" if not q else "nobody" if not q["keeper"] else "near" if q["near"] else "far"), "completed" if done else "not completed"] += 1
print("orders", *(f"{a}: {b}" for a, b in sorted(n.items(), key=str)), sep="\n  "); print("after a refusal", dict(after))
if delay: print(f"handed on {len(delay)}, delay median {statistics.median(delay):.0f} ms, worst {max(delay)} ms")
print("keeper of the Arc Lightnings that came", dict(keep))
