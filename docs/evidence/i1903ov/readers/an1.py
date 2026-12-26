# what each press takes off, against the best moment while the spell was ready; the signs before a press; overlaps
import pickle,sys,bisect,statistics as S,collections as C
from defs import *
SETS=[x.split("=") for x in sys.argv[1:]] if __name__=="__main__" else []
med=lambda v:S.median(v) if v else float('nan')
def tank(p): return any(z in p['spec'] for z in TANK)
def feats(p,t):
    H=p['H']; T=p['_T']; i=bisect.bisect_left(T,t); 
    a={x[6] for x in H[bisect.bisect_left(T,t-2):bisect.bisect_right(T,t+.5)] if x[3]}
    b=sum(x[1] for x in H[bisect.bisect_left(T,t-3):i]); f=sum(x[1] for x in H[i:bisect.bisect_left(T,t+3)]); f8=sum(x[1] for x in H[i:bisect.bisect_left(T,t+8)])
    hp=p['hp']; j=bisect.bisect_left(hp,(t,))-1; h=hp[j][1] if j>=0 and t-hp[j][0]<4 else None
    return len(a),100*b/p['maxhp'],100*f/p['maxhp'],100*f8/p['maxhp'],h
def go(name,R):
    acc=C.defaultdict(list); mins=C.Counter(); ov=C.defaultdict(lambda:C.Counter()); sg=C.defaultdict(list); rnd=C.defaultdict(list); mn=C.Counter()
    for r in R:
        for g,p in r['P'].items():
            if not p['H'] or not p['maxhp']: continue
            H=p['H']; p['_T']=[x[0] for x in H]; end=H[-1][0]; mins[p['spec']]+=end/60; grp='tank' if tank(p) else 'other'; mn[grp]+=end/60
            by=C.defaultdict(list)
            for t,s in p['press']: by[s].append(t)
            for s,ts in by.items():
                for k,t in enumerate(ts):
                    cd=D[s][6]; w=worth(s,H,t,p['maxhp']); lo=t if not k else max(ts[k-1]+min(cd,t-ts[k-1]),0); hi=min(ts[k+1] if k+1<len(ts) else end,t+cd)
                    lo=max(lo,t-cd); grid=sorted({t}|{x[0]-.01 for x in H[bisect.bisect_left(p['_T'],lo):bisect.bisect_left(p['_T'],hi)] if x[1]>0})
                    if len(grid)>250: grid=grid[::len(grid)//250+1]
                    best=max([w]+[worth(s,H,q,p['maxhp']) for q in grid]); later=max([0]+[worth(s,H,q,p['maxhp']) for q in grid if q<=t])
                    acc[p['spec'],s].append((100*w/p['maxhp'],w/best if best else 0,later>w*1.5))
            for t,s in p['press']:
                if s in ROT: continue
                sg[grp].append(feats(p,t))
                others=[(q,u) for q,u in p['press'] if u!=s and u not in ROT and q<=t<q+D[u][4]]; ended=[1 for q,u in p['press'] if u!=s and u not in ROT and q+D[u][4]<=t<q+D[u][4]+3]
                ov[grp]['n']+=1; ov[grp]['overlap']+=bool(others); ov[grp]['chain']+=bool(ended and not others)
            for q in p['_T'][::25]: rnd[grp].append(feats(p,q))
    print('==',name)
    for (sp,s),v in sorted(acc.items(),key=lambda x:(x[0][0],-len(x[1]))):
        if len(v)>=5: print(f"{sp:20} {D[s][0]:24} n {len(v):4} per min {len(v)/mins[sp]:.2f} | taken off a press {med([x[0] for x in v]):5.1f}% of health, a minute {sum(x[0] for x in v)/mins[sp]:6.1f}% | of the best moment {med([x[1] for x in v]):.2f} | under 1%: {sum(x[0]<1 for x in v)/len(v):.0%}")
    for g in sg:
        o=ov[g]; print(g,f"overlap {o['overlap']/o['n']:.0%} chained {o['chain']/o['n']:.0%}")
        for lab,V in (('press',sg[g]),('any hit',rnd[g])):
            print('  ',lab,' '.join(f"{nm} {med([x[i] for x in V if x[i] is not None]):.0f} [{S.quantiles([x[i] for x in V if x[i] is not None],n=4)[0]:.0f},{S.quantiles([x[i] for x in V if x[i] is not None],n=4)[2]:.0f}]" for i,nm in enumerate(('attackers','3s before %','3s after %','8s after %','health'))))
if __name__=="__main__":
  for n,f in SETS: go(n,pickle.load(open(f,'rb')))
