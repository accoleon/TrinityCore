# the most damage within 20 s in each ridge gather, ours over the own log's. A gather: the route pulls whose logged first hits lie within 25 s of each other;
# it lasts from its first hit to the next one's, ours from the first engagement of its spawns. usage: best20.py DB RUN
import sys,sqlite3,pickle,re,json,collections as C,statistics as S
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
HIT=C.defaultdict(dict)
for m in re.finditer(r'^route keystone/(\S+) (\d+) spawn \S+.*?reference first hit (\d+)',GD,re.M): HIT[m[1]][int(m[2])]=int(m[3])
def groups(route):
    o=[]
    for p in sorted((p for p in PL['ridge']['pulls'][route] if p in HIT[route]),key=lambda p:HIT[route][p]):
        if o and HIT[route][p]-HIT[route][o[-1][-1]]<=25: o[-1].append(p)
        else: o.append([p])
    return o
def best(ev,a,z):
    e=[v for v in ev if a<=v[0]<z]; b=s=0; i=0
    for v in e:
        s+=v[1]
        while v[0]-e[i][0]>20: s-=e[i][1]; i+=1
        b=max(b,s)
    return b
A=[]; ok=0
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: print(route,inst,'no stretch'); continue
    L=log(route,refs); G=groups(route); eng={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' order by t",(run,inst)):
        j=json.loads(p); eng.setdefault(j['spawn_id'],(t-st)/1000)
    lt=[HIT[route][g[0]] for g in G]+[L['b'][4]+1]
    ot=[min([eng[s] for p in g for s in PULLS[route][p] if s in eng],default=None) for g in G]; end=x['b'][4] or x['now']; o=[]
    for i,g in enumerate(G):
        if lt[i]>=L['b'][4]: continue
        lb=best(L['ev'],lt[i]-1,min(lt[i+1:]+[1e9])); a=ot[i]
        if a is None or a>=end: o.append(f"pulls {g} log {lb/1e6:.0f}M ours not fought"); A.append(0); continue
        # a gather drawn together with the next one is compared over both
        z=min([q for q in ot[i+1:] if q is not None and q>a+8]+[end+1]); ob=best(x['ev'],a-1,z); q=ob/lb if lb else 0; A.append(q); ok+=q>=.8
        o.append(f"pulls {g} log {lb/1e6:.0f}M ours {ob/1e6:.0f}M = {q:.2f}")
    print(route,inst,' | '.join(o))
print('gathers',len(A),'at 0.8 or more',ok,'median',round(S.median(A),2) if A else None)
