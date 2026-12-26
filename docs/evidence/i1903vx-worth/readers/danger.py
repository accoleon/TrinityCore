"""danger.py LOG.pkl.../DB:PREFIX...: moments (one a second and member, tank apart) by where health would stand after what lands in the next 3 s, with an own defensive ready and none standing:
share of them with an own defensive pressed within 1 s before to 1.5 s after."""
import sys,collections as C,bisect
sys.argv[1:],F=[],sys.argv[1:]
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/i1903vx-work/py')
from press import logkey,ours
from defs import D
from multiprocessing import Pool
def one(f):
    out=C.Counter()
    for k in (logkey(f) if f.endswith('.pkl') else ours(f)):
        side='logs' if k.side=='log' else k.name[:2]
        known=C.defaultdict(set)
        for t,m,b,to in k.casts:
            if D[b]['k'] in('own','immune','absorb'): known[m].add(b)
        for m,sp in k.spec.items():
            if sp in('deathknight blood','druid guardian','monk brewmaster','paladin protection') or not known[m]: continue
            P=sorted((t,b) for t,x,b,to in k.casts if x==m and b in known[m]); T=[h[0] for h in k.hits[m]]; hp=k.hp[m]; 
            for s in range(0,int(k.end)):
                i=bisect.bisect_left(T,s); l=0; g=0
                while i<len(T) and T[i]<s+3: l+=k.hits[m][i][1]; g=max(g,k.hits[m][i][1]); i+=1
                if l<10: continue
                j=bisect.bisect_right(hp,(s,1e9))-1; h=hp[j][1] if j>=0 else 100
                near=any(s-1<=t<=s+1.5 for t,b in P)
                stands=any(t<s-1 and t+D[b]['du']>s for t,b in P if D[b]['du']<20)
                ready=any(not any(t<s-1 and s<t+D[b]['cd'] for t,x in P if x==b) for b in known[m] if D[b]['cd']>=30)
                if stands or not ready: continue
                a=h-l; b='a<=0' if a<=0 else 'b1-10' if a<=10 else 'c11-20' if a<=20 else 'd21-35' if a<=35 else 'e36-50' if a<=50 else 'f51-70' if a<=70 else 'g>70'
                out[side,'to '+b,near]+=1
                out[side,'from '+('a<=35' if h<=35 else 'b36-50' if h<=50 else 'c51-70' if h<=70 else 'd71-90' if h<=90 else 'e>90')+' lands>=25' if l>=25 else 'z',near]+=1
    return out
if __name__=='__main__':
    T=C.Counter()
    with Pool(8) as p:
        for x in p.imap(one,F): T.update(x)
    for w in sorted({k[1] for k in T}): print(f'{w:28}',' '.join(f"{s} {T[s,w,True]/max(1,T[s,w,True]+T[s,w,False]):.2f} of {T[s,w,True]+T[s,w,False]:5}" for s in('logs','uq','ul','vi')))
