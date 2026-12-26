"""areahit.py ARCHIVE...: `pull.area_hit` rows of the ridge plays (an area spell of a member that struck a creature out of the fight) whose target is a boss, with the seconds from the boss's first moment in combat; the Healing Rain or other area cast before it."""
import sys
for f in sys.argv[1:]:
    sys.argv = ['x', f]; sys.modules.pop('common', None)
    from common import *
    for k, v in KEYS.items():
        for n in ("Sentinel of Winter", "Loa Speaker Nanea", "Nalorakk", "The Hoardmonger"):
            b = c.execute("select min(b.begin_ms) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.name=? and b.begin_ms>=?", (v[1], v[2], n, v[3])).fetchone()[0]
            if not b: continue
            for t, g, p in rows(k, "pull", "area_hit", b - 3000, b + 1000):
                if p.get("target") == n: print(f.split('/')[-1], v[0], v[5], f"{sec(k, b):.0f} s {n}: {who(g)} {spell(p.get('spell'))} {(t - b) / 1000:+.2f} s", {x: p[x] for x in p if x not in ("target", "group", "spell")})
