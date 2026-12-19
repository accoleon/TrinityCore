#!/usr/bin/env python3
"""Decisions-unchanged check: per bot type, Guide.step.done, Group run ends and Combat.rotation.cast per bot-minute
in one window. Type: a guid with an event on map 3004 = raid, on map 2825 = den (Den of Nalorakk), else quester.
usage: decisions.py <bots-events.sqlite> <from local "YYYY-MM-DD HH:MM:SS"> <to ...>"""
import sqlite3, sys, time, collections
from datetime import datetime

def ms(s): return int(time.mktime(datetime.strptime(s, "%Y-%m-%d %H:%M:%S").timetuple()) * 1000)
db, a, b = sys.argv[1:4]
t0, t1 = ms(a), ms(b)
mins = (t1 - t0) / 60000
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
typ = {}
for g, m in con.execute("SELECT DISTINCT guid, map FROM event WHERE t>=? AND t<? AND guid IS NOT NULL AND map IN (3004,2825)", (t0, t1)):
    if m == 3004 or typ.get(g) is None: typ[g] = 'raid' if m == 3004 else 'den'
allg = [r[0] for r in con.execute("SELECT DISTINCT guid FROM event WHERE t>=? AND t<? AND guid IS NOT NULL", (t0, t1))]
for g in allg: typ.setdefault(g, 'quester')
n = collections.Counter(typ[g] for g in allg)
def counts(sql):
    c = collections.Counter()
    for g, k in con.execute(sql, (t0, t1)):
        c[typ.get(g, 'quester')] += k
    return c
done = counts("SELECT guid, count(*) FROM event WHERE t>=? AND t<? AND subsystem='Guide' AND feature='step' AND type='done' GROUP BY guid")
cast = counts("SELECT guid, count(*) FROM event WHERE t>=? AND t<? AND subsystem='Combat' AND feature='rotation' AND type='cast' GROUP BY guid")
print(f"window {a} .. {b} ({mins:.1f} min); bots with any event: " + ", ".join(f"{k} {n[k]}" for k in ('quester','den','raid')) + f", total {len(allg)}")
print("type\tbots\tstep.done\tper bot-min\trotation.cast\tper bot-min")
for k in ('quester', 'den', 'raid'):
    nb = max(n[k], 1)
    print(f"{k}\t{n[k]}\t{done[k]}\t{done[k]/nb/mins:.3f}\t{cast[k]}\t{cast[k]/nb/mins:.2f}")
ends = con.execute("SELECT json_extract(payload,'$.lfg_dungeon'), json_extract(payload,'$.ended_by'), count(*) FROM event WHERE t>=? AND t<? AND subsystem='Group' AND feature='run' AND type='end' GROUP BY 1,2", (t0, t1)).fetchall()
print("Group run ends: " + (", ".join(f"{d} {e} x{c}" for d, e, c in ends) or "none"))
kills = con.execute("SELECT count(*) FROM event WHERE t>=? AND t<? AND subsystem='Group' AND feature='pull' AND type='kill'", (t0, t1)).fetchone()[0]
print(f"Group.pull.kill {kills}")
