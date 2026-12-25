# Cryo Surge 1239860 (its hits: 1239871) inside the measured window: windows of its hits, dispels in the 6 s after each window's first hit, ours beside the logs. Our assigned
# dispels are `dispel_cast` rows, which answers.py does not read (it counts cast_verified / cast_unverified only). usage: cryo.py DB RUN
import sys,sqlite3,json,pickle,statistics as S,collections as C
from parts import *
E='/home/accoleon/wowmidnight-runtime/evidence/'
refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb'))
def win(ts):
    w=[]
    for t in sorted(ts):
        if not w or t>w[-1]+6: w.append(t)
    return w
SELF={'Cleanse':4987,'Purify':527,'Purify Spirit':77130}; HEAL={65:'Cleanse',257:'Purify',264:'Purify Spirit'}
L=C.defaultdict(lambda:[0,0,0,[]])
for run,k in K.items():
    h=win(x[0] for v in refs[run]['U'].values() for x in(v.get('hit')or[]) if x[4]==1239871)
    s=next(HEAL.get(i) for i in HEAL if any(p[0].startswith({65:'Paladin-Holy',257:'Priest-Holy',264:'Shaman-Restoration'}[i]) for p in k['pl'].values()))
    c=[x[0] for x in k['casts'] if x[3]=='cast' and x[1] in k['pl'] and k['ab'].get(x[2]) in('Cleanse','Purify','Purify Spirit','Mass Dispel','Detox')]
    for w in h:
        q=[t-w for t in c if 0<=t-w<=6]; L[s][0]+=1; L[s][1]+=len(q); L[s][2]+=bool(q); L[s][3]+=q[:1]
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); O=C.defaultdict(lambda:[0,0,0,[],0]); app=C.Counter(); age=C.defaultdict(list)
for kid,inst,route,st in d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    a=st+x['b'][0]*1000; z=min(st+x['b'][-1]*1000 if x['b'][-1] else 9e15,a+607000)
    s=HEAL.get(d.execute("select spec from keystone_member where keystone_run=? and role='healer'",(kid,)).fetchone()[0])
    h=win(t/1000 for t, in d.execute("select distinct t from damage_taken where run_id=? and instance_id=? and spell=1239871 and t between ? and ?",(run,inst,a,z)))
    ev=[(t/1000,ty,json.loads(p)) for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and type in('dispel_cast','cast_verified','cast_unverified') and t between ? and ?",(run,inst,a,z+7000))]
    c=[t for t,ty,j in ev if ty=='dispel_cast' and j['spell'] in SELF.values()]; old=[t for t,ty,j in ev if ty!='dispel_cast' and j.get('spell') in SELF.values()]
    for w in h:
        q=[t-w for t in c if 0<=t-w<=6]; o=O[s]; o[0]+=1; o[1]+=len(q); o[2]+=bool(q); o[3]+=q[:1]; o[4]+=sum(0<=t-w<=6 for t in old)
    for p, in d.execute("select payload from event_row where run_id=? and instance_id=? and feature='dispel' and type='ended' and payload like '%1239860%' and t between ? and ?",(run,inst,a,z)):
        j=json.loads(p); app[j['why']]+=1; age[j['why']].append(j['age_ms'])
md=lambda v:round(S.median(v),1) if v else None
A=[0,0]; B=[0,0]
for s in SELF:
    l,o=L[s],O[s]; A[0]+=o[0]; A[1]+=o[1]; B[0]+=l[0]; B[1]+=l[1]
    print(f"{s:14s} log {l[0]} windows, {10*l[1]/max(1,l[0]):.1f} dispels for 10, median {md(l[3])} s | ours {o[0]} windows, {10*o[1]/max(1,o[0]):.1f} for 10, median {md(o[3])} s; as answers.py counts them {10*o[4]/max(1,o[0]):.1f}")
print(f"all: ours {10*A[1]/max(1,A[0]):.1f}, logs {10*B[1]/max(1,B[0]):.1f}, share {A[1]/max(1,A[0])/(B[1]/max(1,B[0])):.2f} | how the aura ended",dict(app),{k:round(S.median(v)) for k,v in age.items()})
