"""keys.py ARCHIVE: per key result, seconds with penalty, deaths, wipes (all five dead at once), forces, the second each boss pull begins and ends."""
from common import *
for k, (label, run, inst, start, end, route, level) in KEYS.items():
    result, elapsed, forces, deaths, limit = c.execute("select result,elapsed_ms,forces,deaths,limit_ms from keystone_run where id=?", (k,)).fetchone()
    died = rows(k, "death", "died")
    g = ",".join(map(str, guids(k)))
    dead = set(); wipes = 0
    for t, kind, who_ in sorted([(t, 0, g_) for t, g_, _ in died] + [(t, 1, g_) for t, g_, _ in rows(k, "death", "revived")]):
        if kind == 0:
            dead.add(who_)
            if len(dead) == 5: wipes += 1
        else: dead.discard(who_)
    boss = [f"{n} {sec(k, a):.0f}-{sec(k, b):.0f} {r}" for n, a, b, r in c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms between ? and ? order by opened_ms", (run, inst, start, end))]
    print(f"{label} {route} +{level} | {result} {elapsed / 1000 if elapsed else '-'} s | deaths {len(died)} (row {deaths}) | wipes {wipes} | forces {forces} | {'; '.join(boss)}")
