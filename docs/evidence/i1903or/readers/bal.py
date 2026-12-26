from lib import *
import collections as C,sqlite3
r=mc.resolve_ref('24460440',cache); pl=r.players(); act,ab=r.master(); nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
R={g:p['spec'].split('-')[-1] for g,p in pl.items()}; A,B=40,90
Z=C.defaultdict(C.Counter); T=C.Counter(); D=C.Counter(); Dh=C.Counter()
for e in r.events('Healing','Friendlies',check=False):
    t=r.fs(e['timestamp']); g=e.get('targetID')
    if A<=t<B and g in R:
        s=R.get(e.get('sourceID'),'other'); T[s=='Holy',e['type']]+=e.get('amount',0); 
        Z[R[g]][('Holy' if s=='Holy' else 'self' if e.get('sourceID')==g else s,'ABS' if e['type']=='absorbed' else 'heal')]+=e.get('amount',0)
for e in r.events('DamageTaken','Friendlies',check=False):
    t=r.fs(e['timestamp']); g=e.get('targetID')
    if A<=t<B and g in R: D[R[g]]+=e.get('amount',0); Dh[R[g]]+=e.get('absorbed',0) or 0
f=1e3*(B-A); print('LOG type',{k:round(v/f) for k,v in T.items()}); print('dmg to health',{k:round(v/f) for k,v in D.items()},'absorbed',{k:round(v/f) for k,v in Dh.items()})
for k,v in Z.items(): print(k,{a:round(b/f) for a,b in v.most_common(10)})
P=C.Counter()
for e in r.events('Healing','Friendlies',check=False):
    t=r.fs(e['timestamp']); g=e.get('targetID')
    if A<=t<B and g in R and R.get(e.get('sourceID'))=='Holy': P[e['type'],nm(e['abilityGameID'])]+=e.get('amount',0)
print('pal',{k:round(v/f) for k,v in P.most_common(24)})
N={62:'Arcane',266:'Demonology',261:'Subtlety',65:'Holy',268:'Brewmaster'}
for db in('om','oq'):
    d=sqlite3.connect(f'file:../{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; un=dict(d.execute('select id,name from unit')); H=C.defaultdict(C.Counter); D=C.Counter();Ab=C.Counter(); sec=0; P=C.Counter(); AB=C.Counter(); dl=C.Counter()
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(run,)).fetchall():
        M={g:(s,n) for g,s,n in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(ki,))}; by={n:N[s] for s,n in M.values()}; tk=next(g for g in M if M[g][0]==268)
        dead=d.execute('select min(t) from damage_taken where run_id=? and guid in(%s) and killed=1 and t>?'%','.join(map(str,M)),(run,st)).fetchone()[0]; b=min(dead or 1e15,st+B*1000); a0=st+A*1000; sec+=(b-a0)/1000
        for g in M:
            for ta,sp,ef,rw in d.execute('select target,spell,sum(effective),sum(amount) from heal_done where run_id=? and guid=? and t between ? and ? group by 1,2',(run,g,a0,b)):
                if un.get(ta) in by: H[by[un[ta]]]['Holy' if M[g][0]==65 else 'self' if un[ta]==M[g][1] else N[M[g][0]]]+=ef or 0
                if M[g][0]==65: P[nm(sp)]+=ef or 0
            x=d.execute('select sum(health_removed),sum(absorbed) from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,a0,b)).fetchone(); D[N[M[g][0]]]+=x[0] or 0; Ab[N[M[g][0]]]+=x[1] or 0
            for p, in d.execute("select absorbs from damage_taken where run_id=? and guid=? and t between ? and ? and absorbs<>''",(run,g,a0,b)):
                for q in p.split(','): k,v=q.split(':')[:2]; AB[nm(int(k))]+=int(v)
            hp=lambda t:d.execute('select hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone()[0]
            dl[N[M[g][0]]]+=hp(b-1)-hp(a0)
    f=1e3*sec; print('\n'+db,round(sec),'dmg to health',{k:round(v/f) for k,v in D.items()},'absorbed',{k:round(v/f) for k,v in Ab.items()},'health change',{k:round(v/f) for k,v in dl.items()})
    for k,v in H.items(): print(k,{a:round(b/f) for a,b in v.most_common(8)})
    print('pal',{k:round(v/f) for k,v in P.most_common(24)}); print('absorbs by spell',{k:round(v/f) for k,v in AB.most_common(14)})
