# Glacial Tomb waves inside the measured window (from leaving The Hoardmonger's room to the ridge Avatar's death, at most 607 s), ours beside the logs, by route:
# the first cast that ends a root, tombs that ended alive (their member freed), tombs nobody damaged. usage: tombs.py DB RUN
import sys,sqlite3,json,pickle,statistics as S,collections as C
sys.path.insert(0,'.')
from parts import *
E='/home/accoleon/wowmidnight-runtime/evidence/'
FREE={1044,116841,642,58875,227847,446035,31224,45438,1953,1856,212552,20589,100,781,47585}
refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}
K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); A=pickle.load(open(E+'i1903np-ridge/work/avatar.pkl','rb'))
def two(q): return sum(x<=2 for x in q[4])
def med(v): return round(S.median(v),1) if v else None
L={}
for run,k in K.items():
    r=refs[run]; w=sorted(t for ev in A[run].values() for t,ty,s in ev if s==1241463 and ty=='cast'); n=0; un=0; al=0; first=[]
    for t in w:
        tb=[v['ev'] for v in r['U'].values() if v['name']=='Glacial Tomb' and v['ev'] and t-1<v['ev'][0][0]<t+12]
        n+=5; un+=5-len(tb); al+=sum(min([x[2] for x in e if x[2] is not None] or [1])>0 for e in tb)
        c=[x[0]-t for x in K[run]['casts'] if x[3]=='cast' and x[2] in FREE-{100} and x[1] in k['pl'] and -.3<=x[0]-t<9]
        if c: first.append(min(c))
    L[run]=(len(w),n,un,al,first)
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); O=C.defaultdict(lambda:[0,0,0,0,[]]); cap=607; by=C.defaultdict(list); lf=[]
for kid,inst,route,st in d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    a=st+x['b'][0]*1000; z=min(st+x['b'][-1]*1000 if x['b'][-1] else 9e15,a+cap*1000)
    T=d.execute("select c.unit,c.begin_ms,c.end_ms,c.reason,c.end_by,c.end_hp,c.max_hp from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 and begin_ms between ? and ? order by 2",(run,inst,a,z)).fetchall()
    # a tomb nobody struck never enters combat: every tomb seen in the samples counts
    seen=d.execute("select c.unit,min(t),min(hp),max(max_hp) from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 group by 1 having min(t) between ? and ?",(run,inst,a,z)).fetchall()
    dmg={u:s for u,s in d.execute("select d.target,sum(d.amount) from damage_done d join unit u on u.id=d.target where run_id=? and instance_id=? and u.entry=246591 group by 1",(run,inst))}
    kill={u for u,b,e,r,eb,h,m in T if r=='killed' or eb=='killed'}
    W=[]
    for t, in d.execute("select t from event_row where run_id=? and instance_id=? and type='enemy_cast' and payload like '%\"spell\":1241463%' and t between ? and ? order by t",(run,inst,a,z)):
        if not W or t-W[-1]>1500: W.append(t)
    if not W:
        for t in sorted(s[1] for s in seen):
            if not W or t-W[-1]>6000: W.append(t)
    casts=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type in('cast_verified','cast_unverified','root_free') order by t",(run,inst))]
    o=O[route]; o[0]+=len(W)
    held=d.execute("select count(distinct member) from member_aura where 0").fetchall() if 0 else None
    for w in W:
        # a dead member has no tomb: only the living count
        n=sum((d.execute("select hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,g,w-2500,w+2500,w)).fetchone() or (1,))[0]>0 for g, in d.execute("select guid from keystone_member where keystone_run=?",(kid,)).fetchall())
        us=[s for s in seen if w-1500<=s[1]<=w+3500]
        struck=[u for u in {s[0] for s in us}|{t[0] for t in T if w-1500<=t[1]<=w+9000} if dmg.get(u,0)>0]
        o[1]+=n; o[2]+=max(0,n-len(struck)); o[3]+=sum(u not in kill for u in struck)
        c=[(max(0,t-w)/1000,j.get('spell'),j.get('name')) for t,j in casts if j.get('spell') in FREE-{100} and j.get('cast_result',0)in(0,255) and j.get('result','ok')=='ok' and -1200<=t-w<9000]   # a wave's begin is its first sample, up to a second after the landing
        if c: m=min(c); o[4].append(m[0]); by[m[2] or m[1]].append(round(m[0],1))
T=[0,0,0,0,[]]; Z=[0,0,0,0,[]]
for r in sorted(O):
    l=L[logrun(r)]; o=O[r]
    f=lambda q:f"waves {q[0]:3d}, with a freeing cast {len(q[4]):3d} (first, median {med(q[4])} s; at most 2 s in {two(q)}; median of all waves {(lambda v:'none' if v>90 else round(v,1))(S.median(q[4]+[99]*(q[0]-len(q[4]))))}), member-waves {q[1]:3d}, undamaged {q[2]:3d} = {100*q[2]/max(1,q[1]):.0f}%, ended alive {q[3]:3d}, both {100*(q[2]+q[3])/max(1,q[1]):.0f}%"
    print(f"{r:13s} ours {f(o)}\n{'':13s} log  {f(l)}")
    for q,s in((T,o),(Z,l)):
        for i in range(4): q[i]+=s[i]
        q[4]+=s[4]
print('all ours     ',f(T)); print('all logs     ',f(Z)); print({k:(len(v),med(v)) for k,v in by.items()})
