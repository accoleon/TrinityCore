import pickle,collections,sqlite3,json,bisect
from cmp import *
O=norm_ours()
for s in ('dd3','dd5','df2','df3','dn3'):
    show([x for x in O if x['cls']!='Monk' and x['set']+str(x['run'])==s],s)
D={118038:'DbtS',22812:'Bark',61336:'SI',1966:'Feint',31224:'Cloak',5277:'Evasion',108271:'Astral',23920:'Reflect',97462:'Rally',98008:'SLT',108280:'HTT'}
DUR={118038:8,22812:12,61336:6,1966:6,31224:5,5277:10,108271:12,23920:5}
F=collections.defaultdict(dict)
for x in O: F[(x['set'],x['run'],x['party'])].setdefault(x['t0'],{})[x['cls']]=x
CLS={1:'Warrior',4:'Rogue',7:'Shaman',10:'Monk',11:'Druid'}
for sets in (('dd','df'),('dn',)):
  cnt=collections.defaultdict(collections.Counter); dead=collections.defaultdict(collections.Counter); ev=collections.Counter()
  for d in sets:
    c=sqlite3.connect(d+'.sqlite'); bots={g:(n,cl) for g,n,cl in c.execute("select guid,name,class from bot")}
    E=collections.defaultdict(list)
    for r,t,g,p in c.execute("select run_id,t,guid,payload from event where subsystem='Combat' and feature='rotation' and type in ('cast_verified','cast_unverified') order by t"):
        s=json.loads(p).get('spell')
        if s in DUR and g in bots: E[(r,bots[g][0][-2:],CLS[bots[g][1]])].append((t,s))
    for (s,r,pa),ts in F.items():
        if s!=d: continue
        for t0,ms in ts.items():
            for cl,x in ms.items():
                L=E.get((r,pa,cl),[]); on=sorted({D[sp] for t,sp in L if t<=t0+500 and t+DUR[sp]*1000>=t0+1500}); late=sorted({D[sp]+'+' for t,sp in L if t0+500<t<=t0+4200})
                k='|'.join(on+late) or 'none'; cnt[cl][k]+=1; dead[cl][k]+=x['dead']
  print(sets)
  for cl in cnt: print(' ',cl,[(k,v,dead[cl][k]) for k,v in cnt[cl].most_common(12)])
