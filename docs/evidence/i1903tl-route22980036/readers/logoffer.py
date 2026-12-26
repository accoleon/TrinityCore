"""logoffer.py: log 22980036 to second 235: when each member was nearest to each offering's spawn (positions on its own events)."""
import re
from pathlib import Path
src = Path(__file__).with_name("logway.py").read_text().split("cdg=")[0]
exec(src)
mpc = m.load_tool("mplus_compare", m.COMPARE)
ref = mpc.resolve_ref('22980036', mpc.WclCache(m.runtime_root()/"cache"/"warcraftlogs"))
pl = ref.players()
O = {"Berry Bush 11000478": (4297,-4982), "Salmon Pool 11000458": (4219,-5088), "Salmon Pool 11000498": (4248,-5170), "Barrel 11000453": (4309,-5179),
     "Barrel 11000469": (4116,-5127), "Barrel 11000479": (4348,-5170), "Barrel 11000492": (4124,-5115), "Berry Bush 11000480": (4166,-4972)}
near = {}
for kind in ("DamageDone", "Casts", "Healing"):
    for e in ref.events(kind, "Friendlies", check=False):
        t = ref.fs(e['timestamp'])
        if t > 235 or 'x' not in e: continue
        who = e.get('sourceID') if e.get('resourceActor') == 1 else e.get('targetID')
        if who not in pl: continue
        for o, (ox, oy) in O.items():
            for x, y in ((e['x']/100, e['y']/100), (e['y']/100, -e['x']/100), (-e['y']/100, e['x']/100)):
                d = ((x-ox)**2 + (y-oy)**2) ** .5
                near.setdefault((o, pl[who]['spec']), []).append((d, t))
for (o, s), v in sorted(near.items()):
    d, t = min(v)
    if d < 25: print(f"{o}: {s} {d:.0f} yd at {t:.0f} s")
