from st import *
import sqlite3,json
db=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro',uri=True)
SP={'Rogue-Subtlety':(121471,121471,16),'Warrior-Arms':(107574,107574,20),'Shaman-Elemental':(114050,1219480,15)}
from blades import t0
def srcs():
    for r,X in D['ref'].items(): yield 'logs',r,X
    for k,X in D['ours'].items(): yield 'ours',k[1],X
def pack(X,step=5,pad=2.5):
    P=C.defaultdict(set)
    for p in X.values():
        for x in p['d']:
            for k in range(int((x[0]-pad)//step),int((x[0]+pad)//step)+1): P[k].add(x[4])
    return P
def base(X,s):
    g=X[s]['g']; return t0(g)/1000-X[s]['d'][0][0]
def major(g,X,s):
    c,b,d=SP[s]
    if g=='logs': return spans(X[s]['a'],{b},0)
    q=X[s]['g'];B=base(X,s)
    return [(t/1000-B,t/1000-B+d) for t, in db.execute("select t from event where run_id=3 and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=?",(q,c))]
def windows(g,X,s,P):
    p=X[s]; W=C.defaultdict(list)
    for x in p['d']: W[int(x[0]//5)].append(x)
    sp=spans(p['a'],L,0); mj=major(g,X,s)
    for k in sorted(P):
        v=W.get(k,[])
        if not P[k]: continue
        if any(x[5] in BOSS for x in v): continue
        m=k*5+2.5
        yield dict(k=k,pack=len(P[k]),n=len({x[4] for x in v}),v=v,h=any(a<=m<b for a,b in sp),m=any(a<=m<b for a,b in mj),dps=sum(x[2] for x in v)/5000)
