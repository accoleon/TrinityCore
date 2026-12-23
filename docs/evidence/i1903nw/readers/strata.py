# k/s per creature-count stratum with the majors on or off: does the gap survive at equal state?
import sys; sys.path[:0]=['/tmp/nw/r']
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): from blades import *
for s,cast,buff,dur in(('Rogue-Subtlety',121471,121471,16),('Warrior-Arms',107574,107574,20),('Shaman-Elemental',114050,1219480,15)):
    R={}
    for g in('logs','ours'):
        c=C.defaultdict(list)
        src=[(X[s],spans(X[s]['a'],{buff},0)) for r,X in D['ref'].items() if s in X and r!='27596246'] if g=='logs' else []
        if g=='ours':
            for k,X in D['ours'].items():
                q=X[s]['g'];base=t0(q)/1000-X[s]['d'][0][0]; src.append((X[s],[(t/1000-base,t/1000-base+dur) for t, in db.execute("select t from event where run_id=3 and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=?",(q,cast))]))
        for p,sp in src:
            for lo,hi in((5,7),(8,10),(11,13),(14,18)):
                for w in wins(p,lo,hi,L,0):
                    m=w[1]+2.5; c[(lo,w[3],any(a<=m<b for a,b in sp))].append(w[2])
        R[g]=c
    print('==',s,N.get(cast))
    for lo in(5,8,11,14):
        n={g:sum(len(v) for k,v in R[g].items() if k[0]==lo) for g in R}
        std=0
        for h in(0,1):
            for b in(0,1):
                a,o=R['logs'].get((lo,h,b),[]),R['ours'].get((lo,h,b),[])
                if len(a)<4 or len(o)<4: continue
                std+=1
                print(f"  from {lo:2} creatures, haste spell {h}, major {b}: logs {S.mean(a):6.0f} (n {len(a)}, {100*len(a)/n['logs']:.0f}%) ours {S.mean(o):6.0f} (n {len(o)}, {100*len(o)/n['ours']:.0f}%) ratio {S.mean(o)/S.mean(a):.2f}")
        ks=[k for k in R['logs'] if k[0]==lo and len(R['ours'].get(k,[]))>=4 and len(R['logs'][k])>=4]
        A=sum(len(R['logs'][k])*S.mean(R['logs'][k]) for k in ks); O=sum(len(R['logs'][k])*S.mean(R['ours'][k]) for k in ks)
        if A: print(f"     raw ratio {S.mean([x for k,v in R['ours'].items() if k[0]==lo for x in v])/S.mean([x for k,v in R['logs'].items() if k[0]==lo for x in v]):.2f}; at the logs' own mix of states {O/A:.2f}")
