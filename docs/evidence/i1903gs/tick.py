from common import *; import math,sys
for f in sys.argv[1:]:
    T=C.defaultdict(list)
    for s in ours(f):
        P=[]
        for t,g,ty,x,y,d in s['raw']['rows']:
            if g not in s['who'] or not x: continue
            if ty=='damage.taken' and d.get('spell')==1297699: P.append((t,x,y))
            if ty=='avoid.hazard' and d.get('spell_id')==1297701 and d.get('hazard_x'): P.append((t-1,d['hazard_x'],d['hazard_y']))
            if ty=='damage.taken' and d.get('spell')==1297701:
                c=[math.dist((x,y),z[1:]) for z in P if -0.2<=t-z[0]<=35]
                if c: T[s['who'][g]].append(round(min(c),1))
    print(f)
    for k,v in T.items(): v.sort(); print('  ',k,len(v),'above 4.0 yd:',sum(a>4 for a in v),'above 4.5:',sum(a>4.5 for a in v),v[-12:])
