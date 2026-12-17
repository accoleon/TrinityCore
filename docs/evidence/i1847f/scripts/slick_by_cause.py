#!/usr/bin/env python3
"""Submerge 1308556 + Noxious Slick 1309471 damage taken 162.5-190 s per Twin Fangs pull, split by the bot's last
avoidance or encounter row within 3 s before the tick: 'flood' (a Vile Flood front_arc or sweep row), 'slick_escape'
(a ground escape from the Submerge field), 'other' (any other row) and 'none' (no row). Per raid member (/25).
Usage: slick_by_cause.py <bots-events.sqlite> NAME=enc,enc,... [...]"""
import sqlite3, sys, json, collections, statistics as st
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for arg in sys.argv[2:]:
    name, encs = arg.split("=")
    rows = []
    for eid in [int(x) for x in encs.split(",")]:
        o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
        per = collections.Counter()
        for g, t, p in con.execute("select v.guid,v.t,v.payload from event v join encounter_player e on e.guid=v.guid and e.encounter=? "
                                   "where v.type='taken' and v.t between ? and ? and json_extract(v.payload,'$.spell') in (1309471,1308556)",
                                   (eid, o + 162500, o + 190000)):
            d = json.loads(p); amt = d.get("damage", 0) + d.get("absorbed", 0)
            last = con.execute("select feature, type, payload from event where guid=? and t between ? and ? and feature in ('avoid','encounter','spacing') "
                               "and not (feature='avoid' and json_extract(payload,'$.what') in ('clear','finish_cast','cancel_cast')) order by t desc limit 1",
                               (g, t - 3000, t)).fetchone()
            k = "none"
            if last:
                lp = json.loads(last[2]); what = lp.get("what")
                if what in ("front_arc", "sweep") or lp.get("spell") == "Vile Flood" or lp.get("source") == "Vexhul" and what == "front_arc":
                    k = "flood"
                elif what == "ground" and lp.get("source") == "Submerge":
                    k = "slick_escape"
                else:
                    k = "other"
            per[k] += amt
        rows.append({k: v / 25 for k, v in per.items()})
    keys = ["flood", "slick_escape", "other", "none"]
    print(f"{name}: per raid member, median over {len(rows)} pulls: " + ", ".join(f"{k} {st.median(r.get(k, 0) for r in rows):.0f} (total {sum(r.get(k, 0) for r in rows) / len(rows):.0f} mean)" for k in keys))
