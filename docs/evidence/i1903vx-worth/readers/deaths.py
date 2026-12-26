#!/usr/bin/env python3
"""deaths.py [--until S] [--list] PRESSES.pkl FILE.sqlite...: every death of our keys to second S: killer, the member's own answers that stood ready, how long one had
stood ready while the member was under 40 percent, and for each answer that did not the press that had taken it (seconds before, health at it, what it took off).
An ability's recovery is the shortest time seen between two presses of it by one member, in all presses of the pickle (one press in fifty may be shorter)."""
import sys,os,pickle,collections as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import press
from defs import D
OWN={'own','absorb','immune','keep'}
def main():
    a=sys.argv[1:]; until=1e9; show='--list' in a
    if '--until' in a: i=a.index('--until'); until=float(a[i+1]); del a[i:i+2]
    a=[x for x in a if x!='--list']
    gaps=C.defaultdict(list); has=C.defaultdict(lambda:C.defaultdict(set)); took={}
    for k,rows in pickle.load(open(a[0],'rb')):
        if k['side']!='ours': continue
        P=C.defaultdict(list)
        for r in rows: P[r['m'],r['b']].append(r); has[r['spec']][r['b']].add((k['name'],r['m'])); took[k['name'],r['m'],r['b'],round(r['t'],2)]=r
        for (m,b),v in P.items():
            for x,y in zip(v,v[1:]): gaps[v[0]['spec'],b].append(y['t']-x['t'])
    def cd(sp,b):
        g=sorted(gaps.get((sp,b),[])); return max(D[b]['cd']*.5,g[len(g)//50]) if len(g)>=10 else D[b]['cd']
    for f in a[1:]:
        tot=C.Counter(); sec=0; by=C.Counter(); taken=C.Counter()
        for k in press.ours(f):
            end=min(k.end,until); sec+=end; pr=C.defaultdict(list)
            for t,m,b,to in k.casts: pr[m,b].append(t)
            for v in pr.values(): v.sort()
            for t,m,sp,src in sorted(k.deaths):
                if t>end: continue
                s=k.spec[m]; own=[b for b in has[s] if D[b]['k'] in OWN]
                low=t
                for u,h in reversed([x for x in k.hp[m] if x[0]<=t]):
                    if h>=40: break
                    low=u
                ready=[]; gone=[]; longest=0
                for b in own:
                    last=[x for x in pr[m,b] if x<=t]; back=last[-1]+cd(s,b) if last else -1e9
                    if back<=t:
                        ready.append(D[b]['n']); longest=max(longest,t-max(low,back))
                    else:
                        r=took.get((k.name,m,b,round(last[-1],2))); q=(r['off']+r['ab']+r['he']) if r else -1
                        gone.append((D[b]['n'],round(t-last[-1]),round(r['hp']) if r else -1,round(q)))
                        if t-last[-1]>D[b]['du']+1: taken[s,D[b]['n']]+=1
                tot['deaths']+=1; tot['nothing']+=not ready; tot['free>1.5s']+=bool(ready) and longest>1.5; by[s]+=1
                if show: print(f"{k.name:10} {k.route:9} {t:6.0f} {s:20} by {sp}/{src} ready {','.join(ready) or 'nothing'}{f' {longest:.1f} s under 40' if ready else ''} | "+'; '.join(f'{n} {d} s before at {h}% took {q}' for n,d,h,q in gone))
        print(f"## {os.path.basename(f)} to {until:.0f}: {sec:.0f} s, deaths {tot['deaths']} ({1000*tot['deaths']/sec:.2f} per 1000 s), nothing ready {tot['nothing']} ({1000*tot['nothing']/sec:.2f}), an own one free over 1.5 s under 40 percent {tot['free>1.5s']}")
        print('   by specialization',dict(by.most_common())); print('   gone at a death',{' '.join(x):n for x,n in taken.most_common(12)})
main()
