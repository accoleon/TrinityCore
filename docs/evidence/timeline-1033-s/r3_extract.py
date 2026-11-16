#!/usr/bin/env python3
"""r3_extract.py DB T0_MS: Korban's casts, OnHealDone inputs (Debug.timeline.heal_done) and the heal spellhit events from T0 on."""
import sqlite3, sys
db, t0 = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
names = {g: n for g, n in c.execute("select guid,name from bot")}
for t, g, f, ty, p in c.execute("select t,guid,feature,type,payload from event where t>? and ((feature='timeline' and type in ('heal_done','deadly')) or (feature='metrics' and type='spellhit' and payload like '%\"heal\"%') or (feature='heal' and type='cast') or (feature='rotation' and type='cast' and guid in (select guid from bot where name='Korban') and payload like '%\"what\":\"cast\"%')) order by t", (t0,)):
    print(t - t0, names.get(g), f, ty, p[:260])
