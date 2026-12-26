"""Dealer damage a second to Nanea and to totems (active seconds: from first to last strike on each totem), per member; logs then wave."""
import sqlite3,pickle,sys,collections as C,statistics as S
def out(tag,ev):   # ev: member-> [(t,target 'N'|totem id,amt)]
    for m,L in sorted(ev.items()):
        L.sort(key=lambda z:z[0]); T=C.defaultdict(list)
        for t,g,a in L: T[g].append((t,a))
        N=T.pop('N',[]); 
        if not N: continue
        t0,t1=L[0][0],L[-1][0]; tot=sum(a for _,_,a in L)
        r=[]
        for g,h in T.items():
            s=sum(a for _,a in h); 
            if s>1e5: r.append((round(h[-1][0]-h[0][0],1),round(s/1e3)))
        ts=sum(x for x,_ in r); td=sum(y for _,y in r)
        print(tag,m,'overall k/s %.0f'%(tot/(t1-t0)/1e3),'Nanea %.0f'%(sum(a for _,a in N)/1e3/(t1-t0)),'| totem strike s, k',r,'rate %.0f'%(td/max(ts,.1)))
for x in ('24953478','23351536','23320902','26582959'):
    d=pickle.load(open(f'/tmp/qe/log-{x}.pkl','rb')); act=d['act']; pl=d['pl']; T=d['T']; z=d['zero']
    own=lambda s:(act.get(s) or {}).get('petOwner') or s
    N={i for i,a in act.items() if a.get('gameID')==244889}; V={i for i,a in act.items() if a.get('gameID')==272074}
    ev=C.defaultdict(list)
    for e in T['DamageDone','Friendlies']:
        g=e.get('targetID'); a=e.get('amount',0)+e.get('absorbed',0)
        if a and (g in N or g in V):
            p=pl.get(own(e['sourceID'])); ev[str((p or {}).get('spec') if isinstance(p,dict) else getattr(p,'spec',p))[:28]].append(((e['timestamp']-z)/1e3,'N' if g in N else (g,e.get('targetInstance',0)),a))
    out('log '+x,ev)
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ent={u:e for u,e in d.execute('select id,entry from unit')}
for k,i,s0,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
    if i in(3,): continue
    mem={g:(n,s) for g,n,s in d.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    f=d.execute('select begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where u.entry=244889 and instance_id=? order by begin_ms',(i,)).fetchone(); ev=C.defaultdict(list)
    for t,g,tg,a in d.execute('select t,guid,target,amount from damage_done where instance_id=? and amount>0 and t between ? and ?',(i,*f)):
        if ent.get(tg) in(244889,272074): ev[mem[g][1]].append(((t-s0)/1e3,'N' if ent[tg]==244889 else tg,a))
    out(f'{rt} {i}',ev)
