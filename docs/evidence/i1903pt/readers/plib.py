import sys,contextlib,io,math
sys.path[:0]=['/tmp/pn','/tmp/pt']
with contextlib.redirect_stdout(io.StringIO()): from lib import *
Q=pickle.load(open('/tmp/pt/prep.pkl','rb')); PR=Q['p']; EC=Q['ec']
AR={'Rogue-Subtlety':(319175,197835,280720,282449),'Warrior-Arms':(845,50622,446005),'Shaman-Elemental':(77478,)}
RAD={'Rogue-Subtlety':10,'Warrior-Arms':8,'Shaman-Elemental':8}
for P in PR.values():
    P['spT']=[r[0] for r in P['sp']]
    for m in P['m'].values(): m['pT']=[z[0] for z in m['pos']]; m['aT']=[z[0] for z in m['a']]; m['oT']=[z[0] for z in m['o']]
def pos(m,ms,tol=800):
    T=m['pT'];i=bisect.bisect_left(T,ms);c=[m['pos'][j] for j in(i-1,i) if 0<=j<len(T)]
    if not c: return
    if len(c)==2 and c[1][0]-c[0][0]<2*tol and c[1][0]>c[0][0]:
        a,b=c;f=(ms-a[0])/(b[0]-a[0]);return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
    b=min(c,key=lambda z:abs(z[0]-ms)); return (b[1],b[2]) if abs(b[0]-ms)<tol else None
def spat(P,ms,tol=700):
    i=bisect.bisect_left(P['spT'],ms);c=[P['sp'][j] for j in(i-1,i) if 0<=j<len(P['sp'])]
    if not c: return
    b=min(c,key=lambda z:abs(z[0]-ms)); return b if abs(b[0]-ms)<=tol else None
def order(m,ms):
    # open target order at ms: last issued/accepted order without a closing state
    op={}
    i=bisect.bisect_right(m['oT'],ms)
    for t,o in m['o'][max(0,i-40):i]:
        if o['state'] in('issued','accepted','fired'): op[o['order_id']]=(t if o['order_id'] not in op else op[o['order_id']][0],o)
        else: op.pop(o['order_id'],None)
    if not op: return None
    return max(op.values(),key=lambda z:z[0])
def owner(m,ms):
    on={}
    for t,ty,c in m['cl']:
        if t>ms: break
        on[c['owner']]=(ty,t,c)
    q=[(t,o,c.get('caller')) for o,(ty,t,c) in on.items() if ty=='claim' and t+20000>ms]
    return max(q)[1:] if q else None
def batches(X,s):
    H=C.defaultdict(list);E={}
    for q,p in X.items():
        for x in p['d']: H[x[4]].append(x[0]);E[x[4]]=x[5]
    for v in H.values(): v.sort()
    b=[]
    for x in X[s]['d']:
        if x[1] in AR[s]:
            if b and b[-1][0]==x[1] and x[0]-b[-1][1]<.06: b[-1][2].add(x[4]);b[-1][3]+=x[2]
            else: b.append([x[1],x[0],{x[4]},x[2]])
    for sp,t,hit,dm in b:
        if any(E[c] in BOSS for c in hit): continue
        al=set(hit)
        for c,v in H.items():
            if v[0]<=t<=v[-1]:
                i=bisect.bisect_left(v,t+.0001)
                if t-v[i-1]<4 and i<len(v) and v[i]-t<4: al.add(c)
        yield sp,t,hit,al,dm
def d2(a,b,x,y): return math.hypot(a-x,b-y)
