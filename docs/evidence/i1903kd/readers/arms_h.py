import sys,importlib.machinery,importlib.util,json,collections as C,statistics as st,sqlite3,os
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); A,B=1295,1398
cs=[(r.fs(e['timestamp']),e) for e in r.events('Casts','Friendlies',A-20,B) if e.get('sourceID')==4 and e['type']=='cast']
dm=[(r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',A,B) if e.get('sourceID')==4 and e['type']=='damage' and e.get('targetID') not in ()]
tg=C.Counter(); [tg.update({e['targetID']:e['amount']}) for t,e in dm]; NA=tg.most_common(1)[0][0]
print('sample',json.dumps(next(e for t,e in dm if e['abilityGameID']==12294))[:900])
def state(t,av,co,po): return ('A' if any(0<=t-x<20 for x in av) else '-')+('S' if any(0<=t-x<10 for x in co) else '-')+('P' if any(0<=t-x<30 for x in po) else '-')
f=lambda i:[t for t,e in cs if e['abilityGameID']==i]
R=C.defaultdict(lambda:C.defaultdict(list)); av,co,po=f(107574),f(167105),f(1295132)
for t,e in dm:
    if e['targetID']!=NA or e.get('hitType')!=1: continue
    R[e['abilityGameID']][state(t,av,co,po)].append((e['amount']+e.get('absorbed',0))/4657)
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903kd/logs/worldserver/bots-events.sqlite?mode=ro',uri=True); O=C.defaultdict(lambda:C.defaultdict(list))
print('ours',c.execute("select payload from event where run_id=8 and type='done' and payload like '%\"spell\":12294,%' and payload like '%244889%' limit 1").fetchone()[0][:900])
for run,g in c.execute("select distinct run_id,guid from event where run_id in(7,8) and type='cast_verified' and payload like '%\"spell\":12294,%' and payload like '%244889%'").fetchall():
    x=C.defaultdict(list)
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and type='cast_verified'",(run,g)): x[int(json.loads(p)['spell'])].append(t/1000)
    pt=[t/1000 for t, in c.execute("select t from event where run_id=? and guid=? and type='used' and payload like '%damage_potion%'",(run,g))]
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and type in('done','white') and payload like '%\"target_entry\":244889,%'",(run,g)):
        d=json.loads(p)
        if d.get('crit') or not d.get('amount'): continue
        k=d.get('spell') or 1; O[k][state(t/1000,x[107574],x[167105],pt)].append(d['amount']/4398)
for k in sorted(R,key=lambda k:-sum(map(len,R[k].values()))):
    q=[(z,len(R[k][z]),round(st.median(R[k][z]),2),len(O[k][z]),round(st.median(O[k][z]),2) if O[k][z] else None, round(st.median(O[k][z])/st.median(R[k][z]),2) if O[k][z] else None) for z in sorted(R[k]) if len(R[k][z])>1]
    print(k,r.ability(k) if hasattr(r,'ability') else '',q)
