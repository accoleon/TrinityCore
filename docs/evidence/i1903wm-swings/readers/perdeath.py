"""perdeath.py ARCHIVE: per death the auras on the member at the death (spell@seconds held), the yards it walked in the last 6 s, whether a Glacial Tomb held it, and the last 3 s of hits (seconds before, creature, spell, health removed)."""
from common import *
import math
unit = {i: n for i, n in c.execute("select id,name from unit")}
for k, (l, run, inst, start, end) in KEYS.items():
    for t, g, d in rows(k, "death", "died"):
        on = {}
        for at, sp, what in c.execute("select t,spell,what from member_aura where guid=? and run_id=? and t between ? and ? order by t", (g, run, start, t - 100)):
            if what == 0: on.setdefault(sp, at)
            elif what == 2: on.pop(sp, None)
        P = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by t", (g, t - 6000, t)).fetchall()
        walked = sum(math.dist(a, b) for a, b in zip(P, P[1:])) / 100
        hits = c.execute("select t,source,spell,health_removed from damage_taken where guid=? and run_id=? and t between ? and ? and health_removed>0 order by t", (g, run, t - 3000, t + 200)).fetchall()
        interesting = {s: round((t - a) / 1000, 1) for s, a in on.items() if s in (1241464, 1309951, 1022, 642, 25771, 408, 119381, 1252825, 1265968, 1239040)}
        print(f"{l} {sec(k, t):.1f} {SPEC[MEMBERS[g][2]]} walked {walked:.0f} yd | auras {interesting} | " + "; ".join(f"-{(t - a) / 1000:.1f} {unit.get(s, '?')} {sp} {h // 1000}k" for a, s, sp, h in hits[-9:]))
