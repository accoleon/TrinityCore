"""Casts of one member in a window with the creatures the party strikes. seq.py DB|- ROUTE KEY SPEC FROM TO"""
from aur import *
db,route,key,spec,a,z=sys.argv[1:7]; a=float(a); z=float(z)
s=load_ref(route) if key=='log' else [o for o in load_ours(db,route) if o.name==key][0]
tg=C.defaultdict(set)
for d in s.dmg: tg[int(d[0])].add(d[4])
own=C.defaultdict(C.Counter)
for d in s.dmg:
    if d[1]==spec: own[int(d[0])]['d']+=d[3]
line=None
for c in s.casts:
    if c[1]==spec and a<=c[0]<z:
        x=int(c[0])
        if x!=line: print(f'\n{x:4d} n{len(tg[x]):2d} {own[x]["d"]/1e3:6.0f}k',end=' '); line=x
        print(f'{c[0]%1:.2f}'[1:]+' '+SPELLS.name(c[2]),end='; ')
print()
