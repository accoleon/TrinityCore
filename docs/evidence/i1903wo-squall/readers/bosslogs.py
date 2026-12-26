"""bosslogs.py: Sentinel of Winter in the stored logs: seconds from the first blow on her to the last, with the key level."""
from logbase import *
for run in RUNS:
    try: L = Log(run); ev = [L.t(e) for e in L.ev('DamageDone', 'Friendlies', None, None) if e['type'] == 'damage' and L.ent(e.get('targetID')) == 244100]
    except Exception as x: print(run, 'not read', repr(x)[:80]); continue
    print(run, 'level', getattr(L.r, 'level', None) or getattr(L.r, 'key_level', '?'), f'{max(ev) - min(ev):.0f} s' if ev else '-')
