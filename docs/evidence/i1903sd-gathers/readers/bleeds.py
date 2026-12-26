# every Razor Dive bleed: ticks, overlap, health at first tick and least, healing and absorbs received during it, by victim; logs and ours
import pickle,sys,sqlite3,collections as C,statistics as S,bisect
from ab import ours
REF={'log-23320902':'23320902','log-23351536':'23351536','log-24460440':'24460440','log-24953478':'24953478'}
W=(0,600)
def runs(ticks,gap=2.2):
    out=[]
    for t in sorted(ticks):
        if out and t[0]-out[-1][-1][0]<=gap: out[-1].append(t)
        else: out.append([t])
    return out
def summ(lab,rows):
    # rows: (n ticks, least hp pct, heal effective + absorbed M/s, start hp, casters)
    if not rows: return
    q=lambda x,p: sorted(x)[int(p*(len(x)-1))]
    print(f"{lab:22s} bleeds {len(rows):4d} | ticks med {S.median(r[0] for r in rows):.0f} p90 {q([r[0] for r in rows],.9)} | start hp {S.median(r[3] for r in rows):.0f} | least hp med {S.median(r[1] for r in rows):.0f} p10 {q([r[1] for r in rows],.1):.0f} | loss k/s {S.median(r[4] for r in rows):.0f} | heal k/s med {S.median(r[2] for r in rows):.0f} p10 {q([r[2] for r in rows],.1):.0f} | strikers>1 {sum(r[5]>1 for r in rows)}")
if __name__=='__main__':
  for rt,r in REF.items():
    o=pickle.load(open(f'../ref/{r}.pkl','rb')); pl=o['players']
    T=C.defaultdict(list); L=C.defaultdict(list); H=C.defaultdict(list)
    for t,e in o['DamageTaken','Friendlies']:
        if e['type']!='damage' or e.get('targetID') not in pl or not W[0]<=t<W[1]: continue
        L[e['targetID']].append((t,(e.get('amount',0)+e.get('absorbed',0)),100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1)) if e.get('maxHitPoints') else None))
        if e['abilityGameID'] in(1238439,): T[e['targetID']].append((t,e.get('sourceInstance',0)))
    for t,e in o['Healing','Friendlies']:
        if e.get('targetID') in pl and e['type'] in('heal','absorbed'): H[e['targetID']].append((t,e.get('amount',0)+(e.get('absorbed',0) or 0)))
    rows=[]
    for g,x in T.items():
        for b in runs(x):
            a,z=b[0][0]-.3,b[-1][0]+.1
            if len(b)<3: continue
            hp=[h for t,_,h in L[g] if a<=t<=z and h is not None]
            rows.append((len(b),min(hp) if hp else 100,sum(v for t,v in H[g] if a<=t<=z)/(z-a)/1e3,hp[0] if hp else 100,sum(v for t,v,_ in L[g] if a<=t<=z)/(z-a)/1e3,len({s for _,s in b})))
    print('##',rt); summ('log',rows)
    for path in ('rm','rs','rv','rl'):
      allr=[]
      for d,rn,key,i,st,lv,route,mem in ours(f'/tmp/i1903sd-work/db/{path}.sqlite'):
        if route!=rt: continue
        for g in mem:
            x=[((t-st)/1000,s) for t,s in d.execute("select t,source from damage_taken where run_id=? and guid=? and spell=1238439 and t between ? and ?",(rn,g,st,st+W[1]*1000))]
            for b in runs(x):
                if len(b)<3: continue
                a,z=b[0][0]-.3,b[-1][0]+.1
                l=d.execute("select t,coalesce(health_removed,0)+coalesce(absorbed,0),100.0*(hp-coalesce(health_removed,0))/max_hp,100.0*hp/max_hp from damage_taken where run_id=? and guid=? and t between ? and ? order by t",(rn,g,st+a*1000,st+z*1000)).fetchall()
                u=d.execute("select id from unit where low=? and entry=0 and guid like 'Player%'",(g,)).fetchone()
                h=d.execute("select sum(effective+coalesce(absorbed,0)) from heal_done where run_id=? and instance_id=? and target=? and t between ? and ?",(rn,i,u[0] if u else -1,st+a*1000,st+z*1000)).fetchone()[0] or 0
                h+=sum(0 for _ in ())
                ab=d.execute("select sum(coalesce(absorbed,0)) from damage_taken where run_id=? and guid=? and t between ? and ?",(rn,g,st+a*1000,st+z*1000)).fetchone()[0] or 0
                allr.append((len(b),min(q[2] for q in l),(h+ab)/(z-a)/1e3,l[0][3],sum(q[1] for q in l)/(z-a)/1e3,len({s for _,s in b})))
      summ(f'ours {path}',allr)
