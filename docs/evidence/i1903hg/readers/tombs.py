# Each Glacial Tomb (creature 246591): lifetime, damage by member with the first strike, who was entombed
from common import *
A=[]
for P in parties():
    d=P.ev("feature='damage' and type in('done','white') and json_extract(payload,'$.target') like '%Tomb%'")
    eng={}
    by=collections.defaultdict(list)
    for r in d: by[r[5].get('target_guid')].append(r)
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464")
    k={}
    # volleys: ticks grouped per member
    vol=[]
    for r in tk:
        if vol and r[0]-vol[-1]['t0']<9000 : vol[-1]['m'].setdefault(r[1],[]).append(r[0])
        else: vol.append(dict(t0=r[0],m={r[1]:[r[0]]}))
    for v in vol:
        t0=v['t0']-2000
        s=[]
        for gid,rs in by.items():
            if not(t0-500<rs[0][0]<t0+9000): continue
            c=collections.Counter(); f={}
            for r in rs: n=P.names[r[1]][:4]; c[n]+=r[5].get('damage') or r[5].get('amount') or 0; f.setdefault(n,round((r[0]-t0)/1000,1))
            s.append((round((rs[0][0]-t0)/1000,1),round((rs[-1][0]-t0)/1000,1),{n:(f[n],round(c[n]/1e6,1)) for n in c}))
        A+= [ (max(x)-t0)/1000 for x in v['m'].values()]
        print(P.suf,round((t0-P.o)/1000),'entombed to',{P.names[g][:4]:round((max(x)-t0)/1000) for g,x in v['m'].items()},'| tombs struck first,last,by',s)
print('last tick after landing, s',collections.Counter(round(a) for a in A))
