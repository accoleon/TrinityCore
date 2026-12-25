"""The healer's healing in the seconds a member it reaches is below 80 %: standing and walking (more than 2 yd in the second), effective and raw, k a second. Logs, then ours (three archives)."""
import sys,collections,sqlite3,math
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
def show(tag,R):
    f=lambda w:(len(R[w]),sum(r[0] for r in R[w])/max(1,len(R[w]))/1e3,sum(r[1] for r in R[w])/max(1,len(R[w]))/1e3)
    s,w=f(0),f(1); print(f"{tag:16s} standing {s[0]:4d} s effective {s[1]:4.0f} raw {s[2]:4.0f} | walking {w[0]:4d} s effective {w[1]:4.0f} raw {w[2]:4.0f} | walking over standing {w[1]/max(1,s[1]):.2f}")
allr={0:[],1:[]}
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); h=(x.by_role('healer') or x.by_role('heal'))[0]; f=lambda e:x.fs(e['timestamp']); hp={}; ps=collections.defaultdict(dict)
    pl=[p for q in ('tank','healer','dps') for p in x.by_role(q)]
    H=[e for e in x.events('Healing','Friendlies',10,260,check=False)]; T=x.events('DamageTaken','Friendlies',10,260,check=False)
    S=collections.defaultdict(dict)
    for e in sorted(H+T,key=lambda e:e['timestamp']):
        if e.get('maxHitPoints',0)>5e5 and e.get('targetID') in pl and e.get('resourceActor',2)==2 or (e.get('maxHitPoints',0)>5e5 and e.get('sourceID')==e.get('targetID')): S[int(f(e))][e['targetID']]=min(S[int(f(e))].get(e['targetID'],1),e['hitPoints']/e['maxHitPoints'])
    tr=sorted(cor.tracks(x)[h]); at=lambda t:next((q[1:3] for q in reversed(tr) if q[0]<=t),tr[0][1:3]); by=collections.defaultdict(lambda:[0,0])
    for e in H:
        if e.get('sourceID')==h: by[int(f(e))][0]+=e.get('amount',0); by[int(f(e))][1]+=e.get('amount',0)+e.get('overheal',0)
    R={0:[],1:[]}
    for s in range(15,255):
        if any(v<.8 for v in S[s].values()): R[int(math.dist(at(s-.5),at(s+1.5))>4)].append(by[s])
    show('log '+r,R); [allr[w].extend(R[w]) for w in R]
show('logs',allr); tot={0:[],1:[]}
for db,run in (('/tmp/nj/w/bots-events.sqlite',6),('/tmp/nj/nh/bots-events.sqlite',4)):
    c=sqlite3.connect('file:%s?mode=ro'%db,uri=True); R={0:[],1:[]}
    for rt,inst,s0,k in c.execute('select route,instance_id,started_ms,id from keystone_run where run_id=? order by 1',(run,)).fetchall():
        M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(k,))}; h=[g for g in M if 'heal' in M[g]][0]; P=collections.defaultdict(dict)
        for t,g,X,Y,hp,mx in c.execute('select t,guid,x,y,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,inst,s0+10000,s0+260000)):
            if g in M: P[(t-s0)//1000].setdefault(g,(X/100,Y/100,hp/mx))
        by=collections.defaultdict(lambda:[0,0])
        for t,a,e in c.execute('select t,amount,effective from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ?',(run,inst,h,s0+10000,s0+260000)): by[(t-s0)//1000][0]+=e or 0; by[(t-s0)//1000][1]+=a or 0
        for s in P:
            if h in P[s] and h in P.get(s+1,{}) and P[s][h][2]>0 and any(0<v[2]<.8 and math.dist(v[:2],P[s][h][:2])<=40 for v in P[s].values()): R[int(math.dist(P[s][h][:2],P[s+1][h][:2])>2)].append(by[s])
    show('ours '+db.split('/')[-1][:4]+str(run),R); [tot[w].extend(R[w]) for w in R]
show('ours',tot)
