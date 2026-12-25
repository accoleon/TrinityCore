"""Yards between tank and healer, each second of gathers 1 and 2 (the windows of gathertime.py), both alive: our keys and the five logs.
python3 tankdist.py <archive> <run>"""
import sys,math,statistics as st
from common import *
src=open(__file__.rsplit('/',1)[0]+'/logs.py').read().split('def log(r)')[0]; exec(src)
G=open(__file__.rsplit('/',1)[0]+'/gathertime.py').read(); exec(G[G.index('# route:'):G.index('for f,run in zip')])
def row(tag,v):
    if not v: return f"{tag} -"
    v=sorted(v); return f"{tag} median {st.median(v):3.0f} p90 {v[int(.9*(len(v)-1))]:3.0f} max {v[-1]:3.0f} yd ({len(v)} s, over 40 yd {sum(x>40 for x in v)} s)"
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); tk=x.by_role('tank')[0]; h=(x.by_role('healer') or x.by_role('heal'))[0]; tr=cor.tracks(x)
    _,a1,b1,_,a2,b2=LOG['log-'+r]
    for j,(a,b) in enumerate(((a1,b1),(a2,b2)),1):
        v=[]
        for s in range(a,b+1):
            P=[min([q for q in tr.get(m,[]) if abs(q[0]-s)<2],key=lambda q:abs(q[0]-s),default=None) for m in (h,tk)]
            if all(P) and all(q[3]>0 for q in P): v.append(math.dist(P[0][1:3],P[1][1:3]))
        print(row(f"log  {r} gather {j}",v))
c=open_db(sys.argv[1]); run=int(sys.argv[2]); pool={}
for n,inst,s,rt,M in keys(c,run):
    if rt not in LOG: continue
    n1,_,_,n2,_,_=LOG[rt]; U={}
    for u,low,e,b,en,hp in c.execute('select q.unit,u.low,u.entry,q.begin_ms,q.end_ms,q.end_hp from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and q.begin_ms>=? order by q.begin_ms',(run,inst,s-5000)):
        if e in SUMMON or low in OFF or low in PATROL.get(rt,()): continue
        z=U.setdefault(u,[(b-s)/1000,None]); z[1]=(en-s)/1000 if en and not hp else None
    L=sorted(U.values(),key=lambda z:z[0]); h=[g for g in M if 'heal' in M[g][2]][0]; tk=[g for g in M if M[g][2]=='tank'][0]
    S=samples(c,run,M,s,s+300000)
    for j,(lo,hi) in enumerate(((0,n1),(n1,n1+n2)),1):
        g=L[lo:hi]
        if len(g)<hi-lo: continue
        a=g[0][0]; b=300 if any(z[1] is None for z in g) else min(300,max(z[1] for z in g))
        v=[]
        for q in range(int(a),int(b)+1):
            P,T=at(S[h],s+q*1000),at(S[tk],s+q*1000)
            if P and T and P[4] and T[4]: v.append(math.dist(P[1:3],T[1:3]))
        pool.setdefault((rt,j),[]).extend(v)
for (rt,j),v in sorted(pool.items()): print(row(f"ours {rt[4:]} gather {j} (3 keys)",v))
