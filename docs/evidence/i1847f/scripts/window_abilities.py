#!/usr/bin/env python3
"""Per Twin Fangs pull, damage taken per raid member (/25) from 162.5 to 190 s by ability (Submerge 1308556 + Noxious Slick
1309471, Vile Flood 1294605, Sanguine Storm 1306876, Eternal Venom 1303196 and 1290480, all), Sanguine Storm impacts and
victims (an impact = the hits within 0.5 s), and deaths in that window; medians per set. The window does not depend on how
the pull ended. Usage: window_abilities.py <bots-events.sqlite> NAME=enc,enc,... [...]"""
import sqlite3, sys, json, collections, statistics as st
LO, HI = 162500, 190000
SPELLS = {"submerge+slick": (1308556, 1309471), "vile_flood": (1294605,), "sanguine_storm": (1306876,), "eternal_venom": (1303196, 1290480)}
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for arg in sys.argv[2:]:
    name, encs = arg.split("=")
    rows = []
    for eid in [int(x) for x in encs.split(",")]:
        o, e = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
        per = collections.Counter(); storm = []
        for g, t, p in con.execute("select v.guid, v.t, v.payload from event v join encounter_player e on e.guid=v.guid and e.encounter=? "
                                   "where v.type='taken' and v.t between ? and ?", (eid, o + LO, min(e, o + HI))):
            d = json.loads(p); sp = d.get("spell", 0); amt = d.get("damage", 0) + d.get("absorbed", 0)
            per["all"] += amt
            for k, ids in SPELLS.items():
                if sp in ids:
                    per[k] += amt
            if sp == 1306876 and amt > 0:
                storm.append(t)
        storm.sort(); impacts = []
        for t in storm:
            if impacts and t - impacts[-1][0] <= 500:
                impacts[-1][1] += 1
            else:
                impacts.append([t, 1])
        deaths = con.execute("select count(*) from encounter_death where encounter=? and t_ms between ? and ?", (eid, o + LO, o + HI)).fetchone()[0]
        row = {k: v / 25 for k, v in per.items()}
        row.update(enc=eid, impacts=len(impacts), victims=sum(v for _, v in impacts), max_victims=max((v for _, v in impacts), default=0), deaths=deaths)
        rows.append(row)
        print(f"  {name} enc {eid}: " + ", ".join(f"{k} {row.get(k, 0):.0f}" for k in list(SPELLS) + ["all"]) +
              f"; storm impacts {row['impacts']} victims {row['victims']} max {row['max_victims']}; deaths {deaths}")
    print(f"{name} ({len(rows)} pulls) median per raid member: " + ", ".join(f"{k} {st.median(r.get(k, 0) for r in rows):.0f}" for k in list(SPELLS) + ["all"]) +
          f"; storm victims per impact {sum(r['victims'] for r in rows) / max(sum(r['impacts'] for r in rows), 1):.2f}, max {max(r['max_victims'] for r in rows)}; window deaths {sum(r['deaths'] for r in rows)}")
