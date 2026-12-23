# usage: before.py <db>... : each member's health % just before the first hit of every Overwhelming Onslaught window of the Nalorakk
# fights (hp after the hit + the health it took), the largest share of maximum health one window took from a member, and the lowest left.
import sqlite3,json,sys
allb=[];rows=[]
for db in sys.argv[1:]:
  c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); nm=dict(c.execute('select guid,name from bot'))
  for eid,o,e in c.execute('select id,opened_ms,ended_ms from encounter where encounter_id=3209 and ended_ms-opened_ms>40000').fetchall():
    mem={r[0]:r[1] for r in c.execute('select guid,role from encounter_player where encounter=?',(eid,))}
    cd=sorted((t-o)/1000 for g in mem for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and feature='cooldown' and type='cast'",(g,o-3000,e)) if json.loads(p)['spell'] in(31821,97462))
    H={}
    for g in mem:
      for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(g,o,e)):
        d=json.loads(p)
        if d['spell']==1297793: H.setdefault(round(((t-o)/1000-21)/65*2-.3)//1 if 0 else min(range(12),key=lambda k:abs((t-o)/1000-(21+65*(k//2)+25*(k%2)))),{}).setdefault(g,[]).append((t,d))
    for k in sorted(H):
      at=21+65*(k//2)+25*(k%2); cov=any(at-6<x<at+1 for x in cd); out=[]
      for g,hs in H[k].items():
        if nm[g].startswith('Kedrel'): continue
        hs.sort(key=lambda h:h[0]); d=hs[0][1]; b=min(100,100*(d['hp']+d['damage'])/d['max_hp']); tot=100*sum(h[1]['damage'] for h in hs)/d['max_hp']; low=min(100*h[1]['hp']/h[1]['max_hp'] for h in hs)
        out.append((b,tot,low,nm[g]))
      b=min(out); w=min(out,key=lambda x:x[2])
      rows.append((at,cov,b[0],sum(x[0] for x in out)/len(out),w[2],w[3],w[0],w[1]))
      print(db[-9:-7],eid,'Onslaught %d'%at,'covered' if cov else 'open   ','before: lowest %3d%% %-9s mean %3d%% | least left %3d%% %-9s who began at %3d%% and lost %3d%%'%(b[0],b[3],rows[-1][3],w[2],w[3],w[0],w[1]))
import statistics as s
for cov in (0,1):
  r=[x for x in rows if x[1]==cov]; print('covered' if cov else 'open',len(r),'median least left %.0f, worst %.0f; median lowest before %.0f'%(s.median(x[4] for x in r),min(x[4] for x in r),s.median(x[2] for x in r)))
for first in (21,46,86,111,151,176):
  r=[x for x in rows if x[0]==first]; print('Onslaught',first,'n',len(r),'covered',sum(x[1] for x in r),'least left',sorted(round(x[4]) for x in r))
