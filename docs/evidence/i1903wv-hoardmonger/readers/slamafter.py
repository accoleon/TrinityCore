"""slamafter.py [ARCHIVE...]: from a bellow (Ravenous or Hearty) to the next slam: yards from the slam spot of the tank, the healer and the damage dealers, and the angle at the boss between tank and healer, at 2..10 s after the bellow and as the slam begins; the logs, then our archives"""
import pickle,sys,math,collections,sqlite3,statistics as S,glob
sys.path.insert(0,'r')
from slamlog import lin,dif,near
SPOT=(5240.9,4246.5)
q=lambda v:(len(v),*[round(x,1) for x in (S.median(v),S.quantiles(v,n=10)[8],max(v))]) if len(v)>2 else v
def show(name,D,A):
    print(name)
    for ro in('tank','healer','dps'): print('  ',ro,{k:q(D[ro,k]) for k in(2,4,6,8,'slam')})
    print('   angle tank-boss-healer, rad',{k:q(A[k]) for k in(2,4,6,8,'slam')})
R=collections.defaultdict(list); D=collections.defaultdict(list); A=collections.defaultdict(list); hits=[]
for r in pickle.load(open('slamlog.pkl','rb')):
    R[r['rid']].append(r)
    hits+=[(o['spec'],r['ab'],o['hit'],o['abs'],o['unm'],o['max'],r['rid']) for o in r['pl'].values() if 'hit' in o]
for rid,v in R.items():
    d=pickle.load(open(f'logs/{rid}.pkl','rb')); pl=d['players']; act=d['actors']; tr={p:sorted(d['pos'].get(f'{p}.0',[])) for p in pl}
    BT=sorted(s for k in d['pos'] if k.split('.')[0].isdigit() and act.get(int(k.split('.')[0]),('',))[0]=='The Hoardmonger' for s in d['pos'][k])
    for r in v:
        if not r['sinceb'] or r['sinceb']>14: continue
        b=r['land']-r['sinceb']
        for k,t in [(s,b+s) for s in(2,4,6,8)]+[('slam',r['t'])]:
            if k!='slam' and t>=r['t']: continue
            P={p:lin(tr[p],t) for p in pl}; bo=near(BT,t,1)
            for p,x in P.items():
                if x: D[pl[p]['role'],k].append(math.dist(x,SPOT))
            tk=[P[p] for p in pl if pl[p]['role']=='tank'][0]; h=[P[p] for p in pl if pl[p]['role']=='healer'][0]
            if tk and h and bo: A[k].append(dif(math.atan2(tk[1]-bo[2],tk[0]-bo[1]),math.atan2(h[1]-bo[2],h[0]-bo[1])))
show('logs (median, 90 %, largest)',D,A); print('   players struck: spec, spell, taken, absorbed, unmitigated, health, log',hits)
for path in sys.argv[1:]:
    c=sqlite3.connect(f'file:{path}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]; D=collections.defaultdict(list); A=collections.defaultdict(list); H=[]
    u=','.join(str(x) for x, in c.execute('select id from unit where entry=241812'))
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        B=c.execute(f"select t,spell,x,y from creature_sample where run_id=? and instance_id=? and unit in ({u}) order by t",(run,inst)).fetchall(); sl=[]; be=[]
        for t,s,x,y in B:
            if s in(1234021,1235129) and (not sl or t-sl[-1]>6000): sl.append(t)
            if s in(1234681,1235125) and (not be or t-be[-1]>6000): be.append(t)
        mem=c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,)).fetchall()
        for t in sl:
            b=max((x+2500 for x in be if x<t),default=None)
            if not b or t-b>14000: continue
            for k,w in [(s,b+s*1000) for s in(2,4,6,8)]+[('slam',t)]:
                if k!='slam' and w>=t: continue
                P={}
                for g,sp in mem:
                    s=c.execute('select x,y from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1',(g,w-600,w+600,w)).fetchone()
                    if s: P['tank' if sp==250 else 'healer' if sp==65 else g]=(s[0]/100,s[1]/100)
                for ro,x in P.items(): D[ro if ro in('tank','healer') else 'dps',k].append(math.dist(x,(4246.5,-5240.9)))
                bo=min(B,key=lambda z:abs(z[0]-w))
                if 'tank' in P and 'healer' in P: A[k].append(dif(*[math.atan2(P[z][1]-bo[3]/100,P[z][0]-bo[2]/100) for z in('tank','healer')]))
        H+=c.execute(f"select spell,original,health_removed,absorbed,max_hp,guid from damage_taken where run_id=? and spell in(1234021,1235129) and guid in({','.join(str(g) for g,_ in mem)})",(run,)).fetchall()
    show(path.split('/')[-2]+' (median, 90 %, largest)',D,A); print('   players struck: spell, original, health removed, absorbed, max health',[x[:5] for x in H])
