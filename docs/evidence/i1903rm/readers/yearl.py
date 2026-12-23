import json,collections as C,statistics as S,math
d=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903al/units-all.json'))
SP={'16 (12195022)':(4253.5,-5637.6),'17 (12195031)':(4278.3,-5612.8),'18 (12195041)':(4313.,-5601.8),'first valley (12195003)':None}
out=C.defaultdict(list); tot=[]
for r in d:
    U=list(r['units'].values()); Y=[u for u in U if u['id']==241809]; M=[u for u in U if u['id']==241808]; tot.append((r['key'],r['hits'],len(M),len(Y)))
    for n,p in SP.items():
        if not p: continue
        m=[u for u in M if u.get('pos') and math.dist(u['pos'],p)<14]
        if len(m)!=1: continue
        m=m[0]; near=[y for y in Y if y.get('pos') and math.dist(y['pos'],p)<16 and abs(y['first']-m['first'])<40]
        out[n].append((r['key'],r['hits'],len(near),[round(y['first']-m['first'],1) for y in near]))
print('per run key, damage events, Matriarchs, Yearlings'); print(tot)
for n in out:
    q=out[n]; print(n,len(q),'runs; Yearlings near within 40 s:',C.Counter(x[2] for x in q)); print('   +18 and more:',C.Counter(x[2] for x in q if x[0]>=18), [x for x in q if x[0]>=18][:14])
print('stacks: per run, for each Matriarch: seconds alive after each Yearling death within the same fight, summed (stack seconds), by key')
def stackinfo(Ms,Ys):
    """Ms, Ys (first,last): per fight the most Matriarch-stacks at once and stack seconds per Matriarch"""
    sec=0; tl=[]
    for a,b in Ms:
        for y0,y1 in Ys:
            if a<=y1<b and b-y1<150: sec+=b-y1; tl+=[(y1,1),(b,-1)]
    tl.sort(); c=m=0
    for t,x in tl: c+=x; m=max(m,c)
    return sec,m
q=C.defaultdict(list)
for r in d:
    U=list(r['units'].values()); f=lambda e:[(u['first'],u['last']) for u in U if u['id']==e]
    s,m=stackinfo(f(241808),f(241809)); q['24 log' if r['key']==24 else '20-23 log' if r['key']>=20 else 'low'].append((s/max(1,len(f(241808))),m))
import pickle
O=pickle.load(open('/tmp/i1903rm/slim.pkl','rb'))
for (s,k),o in O.items():
    f=lambda e:[tuple(v) for g,v in o['G'].items() if o['ent'].get(g)==e]
    a,m=stackinfo(f(241808),f(241809)); q[f"ours +{o['lv']} {s}"].append((a/max(1,len(f(241808))),m))
for k,v in q.items(): print(k,len(v),'stack seconds a Matriarch median %.0f'%S.median(x[0] for x in v),'most stacks at once (all Matriarchs) median',S.median(x[1] for x in v),'max',max(x[1] for x in v),sorted(x[1] for x in v))
