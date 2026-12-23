"""log_places.py : where the boss stood before each leap to a pile, where its tank was, and how far from the boss each touch lay (run in WORKDIR)."""
import pickle,math,collections as C,bisect,statistics as S
L=pickle.load(open('logs.pkl','rb'))
PILE={1235075:('Bone',4261.8,-5261.9),1235072:('Meat',4263.7,-5218.5),1235076:('Mush',4217.9,-5235.4)};MID=(4246.5,-5240.9)
def samp(P,t,tol=2.5):
    T=P[0]; i=bisect.bisect_left(T,t); c=[j for j in(i-1,i) if 0<=j<len(T)]
    if not c: return None
    j=min(c,key=lambda j:abs(T[j]-t)); return P[1][j] if abs(T[j]-t)<tol else None
def mk(P): return ([q[0] for q in P],[(q[2],-q[1]) for q in P])
A=C.defaultdict(list)
for r in (L if __name__=="__main__" else []):
    lo=r['lo']; bp=mk(r['bpos']); pp={g:mk(v) for g,v in r['pos'].items()}
    tank=next(g for g,s in r['spec'].items() if s in('Blood','Guardian','Brewmaster') and not(s=='Blood' and 'Guardian' in r['spec'].values()))
    print('==',r['run'],r['spec'][tank])
    ms=[(t,a) for t,ty,a,x,y in r['bcast'] if a in PILE and ty=='begincast']; used=set()
    for t,a in ms:
        # last place before the leap: go back while within 4 yd of the pile spot
        s=t
        while samp(bp,s) and math.dist(samp(bp,s),PILE[a][1:])<6 and s>t-6: s-=.2
        q=samp(bp,s); q=samp(bp,s-0.8) or q
        if not q: continue
        d={v[0]:round(math.dist(q,v[1:])) for k,v in PILE.items() if k not in used}; used.add(a)
        tr=[samp(bp,s-k) for k in(12,9,6,3,1)]
        print(f"  {PILE[a][0]} at {t-lo:.0f}: leap from ({q[0]:.0f},{q[1]:.0f}) yds {d} tank {[tuple(map(round,samp(pp[tank],s-k) or (0,0))) for k in(12,8,4,1)]} boss {[tuple(map(round,z)) if z else None for z in tr]}")
    seen=set()
    for t,ty,_,g,a,st in r.get('Debuffs',[]):
        if a!=1234846 or 'remove' in ty or (round(t,1),g) in seen: continue
        seen|={(round(t+d,1),g) for d in(-.1,0,.1)}
        p=samp(pp[g],t);b=samp(bp,t)
        if p and b: A[r['spec'][g]].append((math.dist(p,b),math.dist(p,MID)))
for k,v in sorted(A.items()):
    d=sorted(x[0] for x in v); print(k,len(d),'yd from boss at the touch: median',round(S.median(d),1),'p90',round(d[int(.9*(len(d)-1))],1),'over 8 yd',sum(x>8 for x in d))
