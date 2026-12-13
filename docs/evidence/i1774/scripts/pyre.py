#!/usr/bin/env python3
"""Hungering Pyre 1289855 timeline entries next to the real hits. Usage: pyre.py <bots-events.sqlite> <t_from_ms> [<t_to_ms>]
Per cast-bar entry ('added'): the members it projects on (split count = their number), the projected hit, whether it came from
the learned store, then the SpellHits (type spellhit) of the same cast (the hits within 400 ms of impact) and the per-member
projected vs real hit. Also lists the deadly / defensive / external / followup rows whose driver is the spell."""
import json, re, sqlite3, sys

db, t0 = sys.argv[1], int(sys.argv[2])
t1 = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
SPELL = 1289855
rows = con.execute("select id,t,payload from event where feature='timeline' and type='entry' and payload like ? and t>=? and t<?",
                   (f"%{SPELL}%", t0, t1)).fetchall()
for id_, t, p in rows:
    d = json.loads(p)
    if d["state"] != "added" or d["spell"] != SPELL:
        continue
    members = []
    for part in d["targets"].split("; "):
        m = re.match(r"(\S+) share ([\d.]+) impact_ms (\d+) hit (\d+).*?(learned_hit)?$", part)
        members.append((m.group(1), int(m.group(4)), "learned_hit" in part, "deadly" in part))
    impact = t + d["land_ms"] + 100
    hits = {}
    for (pl,) in con.execute("select payload from event where type='spellhit' and payload like ? and t between ? and ?",
                             (f"%{SPELL}%", impact - 400, impact + 400)):
        h = json.loads(pl)
        hits[h["victim"]] = h["amount"] + h["absorbed"]
    learned = all(m[2] for m in members)
    print(f"entry {id_} t={t} split={len(members)} projected_hit={members[0][1]} {'learned' if learned else 'UNLEARNED'} "
          f"real_hits={len(hits)} real_mean={sum(hits.values())/max(1,len(hits)):.0f}")
    if not learned:
        for name, hit, _, deadly in members:
            print(f"    {name:14s} projected {hit:8d}  real {hits.get(name, '-')}{'  deadly' if deadly else ''}")
for id_, t, ty, p in con.execute("select id,t,type,payload from event where feature='timeline' and type in ('deadly','defensive','external','followup')"
                                 " and payload like ? and t>=? and t<? order by id", (f"%{SPELL}%", t0, t1)):
    d = json.loads(p)
    print(f"{ty} row {id_} t={t} " + json.dumps({k: d.get(k) for k in ("member", "projection_pct", "hp_pct", "damage", "spell_name", "by", "false_alarm") if k in d}))
