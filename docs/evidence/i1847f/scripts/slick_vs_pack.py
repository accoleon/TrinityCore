#!/usr/bin/env python3
"""Per Twin Fangs pull: the bots standing at x >= 665 (the twins' corner, where the Submerge impacts land) at 168.3 s, before
any Vile Flood row, and Submerge 1308556 + Noxious Slick 1309471 per raid member 162.5-190 s; per set the median of the
pulls with <= 10 and > 10 such bots. Usage: slick_vs_pack.py <bots-events.sqlite> NAME=enc,enc,... [...]"""
import sqlite3, sys, json, statistics as st
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for arg in sys.argv[2:]:
    name, encs = arg.split("=")
    pts = []
    for eid in [int(x) for x in encs.split(",")]:
        o, e = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
        tip = 0
        for g, in con.execute("select guid from encounter_player where encounter=?", (eid,)):
            r = con.execute("select x from event where guid=? and t between ? and ? and x is not null order by abs(t-?) limit 1",
                            (g, o + 167300, o + 169300, o + 168300)).fetchone()
            if r and r[0] >= 665:
                tip += 1
        s = 0
        for p, in con.execute("select v.payload from event v join encounter_player e on e.guid=v.guid and e.encounter=? where v.type='taken' "
                              "and v.t between ? and ? and json_extract(v.payload,'$.spell') in (1309471,1308556)", (eid, o + 162500, min(e, o + 190000))):
            d = json.loads(p); s += d.get("damage", 0) + d.get("absorbed", 0)
        pts.append((tip, s / 25))
    lo = [v for t, v in pts if t <= 10]; hi = [v for t, v in pts if t > 10]
    print(f"{name}: " + " ".join(f"{t}:{v:.0f}" for t, v in pts) +
          f" | tip<=10: n={len(lo)} median {st.median(lo) if lo else 0:.0f}; tip>10: n={len(hi)} median {st.median(hi) if hi else 0:.0f}")
