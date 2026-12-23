"""idle round a touch, logs and ours; casts within; ours tank_at walks"""
import os
import pickle,json,math,collections as C,statistics as S,sys,sqlite3
sys.path[:0]=[os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../i1903ml/readers')]; sys.argv=['x','.']
from table import idle
from log_places import mk,samp,L as LG
R,O=pickle.load(open('bosses.pkl','rb')); R=[x for x in R if x['boss'][:3]=='The'];O=[x for x in O if x['boss'][:3]=='The']
def ov(g,a,b): return sum(max(0,min(b,q)-max(a,p)) for p,q in g)
A=C.defaultdict(list); CA=C.defaultdict(C.Counter)
for r in LG:
    seen=set(); bp=mk(r['bpos'])
    for t,ty,_,g,a,st in r.get('Debuffs',[]):
        if a!=1234846 or 'remove' in ty or (round(t,1),g) in seen: continue
        seen|={(round(t+d,1),g) for d in(-.1,0,.1)}
        for x in R:
            if x['run']==r['run'] and x['spec']==r['spec'][g]:
                ga=idle(x['casts'],x['alive']); pp=samp(mk(r['pos'][g]),t);b=samp(bp,t)
                A['log' if r['run']!='26968381' else 'ref',x['spec']].append((ov(ga,t-3,t+3),math.dist(pp,b) if pp and b else None,len(x['casts'])))
                for c in x['casts']:
                    if t-2<=c[0]<=t+2: CA['log' if r['run']!='26968381' else 'ref',x['spec']][c[2]]+=1
for x in O:
    ga=idle(x['casts'],x['alive'])
    for t,k,p,px,py in x['ev']:
        if k=='controller.order' and '"soak"' in p and '"landed"' in p:
            A['ours',x['spec']].append((ov(ga,t-3,t+3),None,0))
            for c in x['casts']:
                if t-2<=c[0]<=t+2: CA['ours',x['spec']][c[2]]+=1
for k in sorted(A): 
    v=A[k]; print(k,'n',len(v),'idle s in 6 s round it',round(S.mean(q[0] for q in v),2),'median',round(S.median(q[0] for q in v),2), CA[k].most_common(9))
if 1:
    T=C.defaultdict(lambda:[0,0,0.])
    for x in O:
        if x['spec'] not in('Blood','Brewmaster'): continue
        ga=idle(x['casts'],x['alive'])
        for t,k,p,px,py in x['ev']:
            if k=='encounter.walk':
                d=json.loads(p)
                if d.get('why')=='tank_at':
                    print(x['spec'],x['enc'],round(t,1),'walk_s',round(d['walk_s'],1),'idle',round(ov(ga,t-d['walk_s'],t),1),{q:d[q] for q in d if q not in('why','walk_s')})
