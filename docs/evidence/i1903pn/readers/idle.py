# idle spans of a dealer at packs of 13 and more: what the rows say in them
from lib import *
import re
s=sys.argv[1]; lim=float(sys.argv[2]); CD=C.Counter(); TOT=0; W=0; ROWS=[]
SKIP={'aura','done','heal'}
for g,r,X in srcs():
    if g!='ours' or s not in X: continue
    B=base(X,s);q=X[s]['g'];P=pack(X)
    ws={w['k'] for w in windows(g,X,s,P) if w['pack']>=13}
    W+=len(ws)
    # casts: actual starts from verified rows minus read_ms; face_hold covers cast time
    ev=[(t,f,json.loads(p)) for t,f,p in db.execute("select t,subsystem||'.'||feature||'.'||type,payload from event where run_id=3 and guid=? and subsystem!='Debug' and feature not in('damage','heal','metrics') order by t",(q,))]
    busy=[]
    for t,f,d in ev:
        if f in('Combat.rotation.cast_verified','Combat.rotation.cast_unverified'):
            a=t-(d.get('read_ms') or 300); busy.append((a,max(t if d.get('spell') in(188443,51505,191634,117014,188196) else a+900,a+900)))
        elif f=='Combat.rotation.cast' and d.get('what')=='face_hold': busy.append((t,t+max(900,d['cast_ms'])))
    busy.sort(); m=[]
    for a,b in busy:
        if m and a<=m[-1][1]: m[-1][1]=max(m[-1][1],b)
        else: m.append([a,b])
    T=[e[0] for e in ev]
    for (a,b),(c,_) in zip(m,m[1:]):
        if c-b<lim*1000: continue
        k=int((b/1000-B)//5)
        if k not in ws and int((c/1000-B)//5) not in ws: continue
        if c-b>15000: continue
        L0=[e for e in ev[bisect.bisect_left(T,b-1200):bisect.bisect_right(T,c)]]
        ROWS.append((c-b,r,b/1000-B,L0)); TOT+=c-b
print(s,'windows',W,'idle spans',len(ROWS),'s',round(TOT/1000),'share %.0f%%'%(TOT/10/(W*5)))
def cls(L0):
    txt=[(f,d) for _,f,d in L0]
    h=lambda f,**k: any(x==f and all(str(d.get(a,'')).startswith(b) for a,b in k.items()) for x,d in txt)
    if any('shelter' in x for x,_ in txt): return 'shelter'
    if h('Combat.rotation.cast',what='not_cast',gate='hazard') or h('Combat.avoid.hazard',what='cancel_cast'): return 'hazard cancels cast'
    if h('Movement.owner.claim',owner='hazard') or h('Combat.avoid.hazard'): return 'hazard walk'
    if h('Combat.rotation.cast',what='not_cast'): return 'not_cast '+next(d.get('gate','') for x,d in txt if d.get('what')=='not_cast')
    if any('threat_hold' in x for x,_ in txt): return 'threat hold'
    if h('Combat.target.assist',what='drop'): return 'target dropped'
    if any('carry' in x or 'chain' in str(d.get('kind','')) for x,d in txt): return 'chain/carry'
    if any('kick' in str(d.get('owner','')) or d.get('kind')=='kick' for x,d in txt): return 'kick'
    return 'other'
H=C.Counter();H2=C.Counter()
for d,r,t,L0 in ROWS: c=cls(L0);H[c]+=d;H2[c]+=1
for c,v in H.most_common(): print('  %4.1f s  %4.1f%% of the time %3d  %s'%(v/1000,v/10/(W*5),H2[c],c))
if len(sys.argv)>3:
    for d,r,t,L0 in sorted(ROWS,key=lambda z:-z[0])[:int(sys.argv[3])]:
        print(f'### {r} {t:.0f} idle {d/1000:.1f}',cls(L0))
        if len(sys.argv)>4:
            for a in L0:
                if re.search('party_sight|cast_verified|projection|moving_cast|enemy_cast',a[1]+str(a[2])): continue
                print('   ',a[1],json.dumps(a[2])[:170])
