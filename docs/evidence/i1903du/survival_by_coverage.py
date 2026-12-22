import sqlite3,json,sys,collections,statistics as st
P={97462:'RC',98008:'SLT',108280:'HTT',61336:'SI',22812:'BS',118038:'DbtS',1966:'Feint',108271:'AS',386208:'DefSt'}
DUR={97462:10,98008:6,108280:10,61336:6,22812:8,118038:8,1966:6,108271:12,386208:12}
out=collections.defaultdict(list)
def run(db,runs):
  c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot')); seen=set()
  for r in runs:
    for e,o,en in c.execute('select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms',(r,)).fetchall():
      pl={g:s for g,s in c.execute('select guid,spec from encounter_player where encounter=?',(e,))}
      if not pl: continue
      p=(r,nm[next(iter(pl))][-2:])
      if p in seen: continue
      seen.add(p); q=','.join(map(str,pl))
      ev=[(g,(t-o)/1000,ty,json.loads(x)) for g,t,ty,x in c.execute(f"select guid,t,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and type in('taken','cast_verified','cast','cast_unverified') order by t",(r,o-3000,en))]
      if max((x['max_hp'] for g,t,ty,x in ev if ty=='taken' and pl[g]!=268),default=0)==0: continue
      B=[]
      for g,t,ty,x in ev:
        if ty=='taken' and x.get('spell')==1234681 and x['kind']=='spell' and (not B or t-B[-1]>20): B.append(t)
      dead={}
      for t,g,sp in c.execute('select t_ms,guid,spell from encounter_death where encounter=?',(e,)): dead.setdefault(g,[]).append((t-o)/1000)
      for n,b in enumerate(B[:3],1):
        casts=[(g,t,x.get('spell')) for g,t,ty,x in ev if ty.startswith('cast') and x.get('spell') in P]
        party={P[s] for g,t,s in casts if s in(97462,98008,108280) and t<=b+1 and t+DUR[s]>b+0.5}
        for g,s in pl.items():
          if s==268: continue
          h=[x for gg,t,ty,x in ev if gg==g and ty=='taken' and abs(t-b)<.4 and x.get('spell')==1234681 and x['kind']=='spell']
          if not h: continue
          own={P[z] for gg,t,z in casts if gg==g and z not in(97462,98008,108280) and t<=b and t+DUR[z]>b}
          lo=min((x['hp']/x['max_hp'] for gg,t,ty,x in ev if gg==g and ty=='taken' and b-.4<=t<=b+10.5 and x['max_hp']),default=1)
          d=any(b-.4<=t<=b+11 for t in dead.get(g,[]))
          out[(n,s,'+'.join(sorted(own)) or 'none','+'.join(sorted(party)) or 'none')].append((d,lo,(h[0]['original'])/1e3))
for a in sys.argv[1:]:
  db,r=a.rsplit(':',1); run(db,[int(x) for x in r.split(',')])

S={71:'Arms',103:'Feral',260:'Outlaw',264:'Resto'}
for n in(1,2,3):
  print('== bellow',n,'(first pulls): died in the hit or its bleed / n, median lowest health %, hit after mitigation k')
  agg=collections.defaultdict(list)
  for (m,s,own,party),v in sorted(out.items(),key=str):
    if m==n: print(f"  {S.get(s,s):7s} own {own:10s} raid {party:12s} {sum(x[0] for x in v):2d}/{len(v):2d}  low {100*st.median(x[1] for x in v):5.1f}%  hit {st.median(x[2] for x in v):5.0f}k")
    if m==n: agg[(S.get(s,s),own!='none')]+=v; agg[('all',own!='none')]+=v
  for k,v in sorted(agg.items()): print('   sum',k[0],'personal' if k[1] else 'no personal',f"{sum(x[0] for x in v)}/{len(v)}")
