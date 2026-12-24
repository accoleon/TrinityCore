"""Earth Bolt and Healing Breeze of a set, seconds 0-N, per party: table.py DB [SECONDS]"""
import json
import sqlite3
import sys
from collections import Counter

BOLT, BREEZE = 1241214, 1297696
q = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
hi = float(sys.argv[2]) if len(sys.argv) > 2 else 420
low = dict(q.execute("select id,low from unit"))
INST = "coalesce(instance_id,json_extract(payload,'$.instance_id'))"
total, ends, landed_by, why = Counter(), Counter(), Counter(), Counter()
print("party route begun kicked stopped landed reflected damageM other | breeze begun kicked completed | deaths withbolt")
for i, s, k in q.execute("select instance_id,started_ms,id from keystone_run order by 1").fetchall():
    top = s + hi * 1000
    ev = [(t, y, json.loads(p)) for t, y, p in q.execute(
        f"select t,type,payload from event_row where {INST}=? and t<? and type in"
        "('enemy_cast_begin','enemy_cast','interrupt_outcome','stop_order','order','kick_refused','enemy_cast_end') order by t,id", (i, top + 4000))]
    members = [g for (g,) in q.execute("select guid from keystone_member where keystone_run=?", (k,))]
    marks = ",".join("?" * len(members))
    stops = [t for (t,) in q.execute(f"select t from event_row where type='stop_cast' and guid in({marks}) and t between ? and ? "
        "and json_extract(payload,'$.loose')=0", (*members, s, top))]
    kicks = [(t, json.loads(p)) for t, p in q.execute(f"select t,payload from event_row where type='interrupt_outcome' and guid in({marks})", members)]
    kicked = {(p["victim_guid"], p["cast"]) for t, p in kicks if p["result"] == "interrupted"}
    hits = [(t, low.get(x), d, a, o) for t, x, d, a, o in q.execute(
        "select t,source,damage,absorbed,outcome from damage_taken where instance_id=? and spell=? and t<?", (i, BOLT, top))]
    row = Counter()
    for t, y, p in ev:
        if y != "enemy_cast_begin" or t >= top or p["spell"] not in (BOLT, BREEZE):
            continue
        n = "bolt" if p["spell"] == BOLT else "breeze"
        row[n] += 1
        end = t + p["cast_ms"]
        if (p["caster_guid"], p["cast_id"]) in kicked:
            row[n + "_kick"] += 1
            continue
        if n == "breeze":
            if any(y2 == "enemy_cast" and p2["spell"] == BREEZE and p2["caster_guid"] == p["caster_guid"] and end - 200 <= t2 <= end + 400 for t2, y2, p2 in ev):
                row["breeze_done"] += 1
            continue
        got = [h for h in hits if h[1] == p["caster_guid"] and end - 100 <= h[0] <= end + 2200]
        done = any(y2 == "enemy_cast" and p2["spell"] == BOLT and p2["caster_guid"] == p["caster_guid"] and end - 200 <= t2 <= end + 400 for t2, y2, p2 in ev)
        if done and got:
            row["reflected" if got[0][4] == "reflect" else "landed"] += 1
        elif not done and any(t < x <= end for x in stops):
            row["stop"] += 1
        else:
            row["other"] += 1
    dmg = sum((d or 0) for _, _, d, _, o in hits) / 1e6
    row["hits"] = sum(1 for h in hits if h[4] != "reflect")
    deaths = [(t, g) for t, g in q.execute(f"select t,guid from event_row where type='died' and feature='death' and guid in({marks}) and t between ? and ?", (*members, s, top))]
    wb = sum(1 for t, g in deaths if q.execute("select count(*) from damage_taken where guid=? and spell=? and damage>0 and t between ? and ?", (g, BOLT, t - 4000, t + 50)).fetchone()[0])
    route = q.execute("select route from keystone_run where id=?", (k,)).fetchone()[0]
    print(i, route, row["bolt"], row["bolt_kick"], row["stop"], row["landed"], row["reflected"], f"{dmg:.1f}", row["other"], "|", row["breeze"], row["breeze_kick"], row["breeze_done"], "|", len(deaths), wb, "| hits", row["hits"])
    total.update(row)
    total.update({"deaths": len(deaths), "withbolt": wb, "dmg": round(dmg * 10)})
    last = {}
    for t, y, p in ev:
        if y == "order" and p.get("kind") == "kick" and t < top:
            last[p["order_id"]] = p
        if y == "kick_refused" and t < top:
            why[p["why"].split("(")[0] + (" no victim" if not p["had_victim"] else "")] += 1
    ends.update((p["spell_name"], p["state"], p["reason"], "step" if p["step_in"] else "") for p in last.values())
print("total", dict(total))
print("orders by ending:")
for k, v in ends.most_common():
    print("  ", v, *k)
print("range refusals:", dict(why))
