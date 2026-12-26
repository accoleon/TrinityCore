"""casts.py ARCHIVE KEY SECOND BEFORE AFTER: verified casts of all five and aura rows of creatures if present."""
from common import *
label, at, b, a = sys.argv[2], *map(float, sys.argv[3:6])
k = next(i for i, v in KEYS.items() if v[0] == label); _, run, inst, start, end = KEYS[k]
lo, hi = start + int((at-b)*1000), start + int((at+a)*1000)
for t,g,p in rows(k,"rotation","cast_verified",lo,hi): print(f"{sec(k,t):.2f} {SPEC[MEMBERS[g][2]]} {spell(p.get('spell')) if isinstance(p.get('spell'),int) else p.get('spell')} {p.get('target')}")
