#!/usr/bin/env python3
"""agg.py FILE.pkl...: the presses of `press.py`, ours beside the logs, by specialization and ability: presses a minute of fight, health at the press, what landed under
it (percent, before its own share), what it took off, and that stretch over the best one within its recovery (1: none was better)."""
import pickle,sys,collections as C,statistics as S
R=[r for f in sys.argv[1:] if not f.startswith('-') for r in pickle.load(open(f,'rb'))]
T=C.defaultdict(float); P=C.defaultdict(list)
for k,rows in R:
    for m,s in k['spec'].items(): T[k['side'],s]+=k['fight']/60
    for r in rows: P[r['side'],r['spec'],r['n']].append(r)
md=lambda v:S.median(v) if v else 0
def line(v,t):
    val=[r['off']+r['ab']+r['he'] for r in v]; reg=[min(1,r['now']/r['best']) for r in v if r['best']>5]
    return f"{len(v):5} {len(v)/max(.1,t):5.2f}/m hp {md([r['hp'] for r in v]):3.0f} lands1.5 {md([r['l15'] for r in v]):4.0f} 5s {md([r['l5'] for r in v]):4.0f} 8s {S.mean([r['l8'] for r in v]):4.0f} took {S.mean(val):5.1f} med {md(val):5.1f} ofbest {md(reg):.2f} mobs {md([r['mobs'] for r in v]):3.0f}"
for s in sorted({k[1] for k in P if k[0]=='ours'}):
    print(f"\n## {s}: ours {T['ours',s]:.0f} min, logs {T['log',s]:.0f} min")
    n=[0,0,0,0]
    for a in sorted({k[2] for k in P if k[1]==s}):
        o,l=P['ours',s,a],P['log',s,a]
        k=(o or l)[0]['k']
        if k in('own','group','absorb','immune','keep'):
            n[0]+=len(o); n[1]+=len(l)
        ro,rl=len(o)/max(.1,T['ours',s]),len(l)/max(.1,T['log',s])
        print(f"  {a} ({k})"+(f"  rate x{ro/rl:.2f}" if rl and ro else ''))
        if o: print('     ours',line(o,T['ours',s]))
        if l: print('     logs',line(l,T['log',s]))
    ro,rl=n[0]/max(.1,T['ours',s]),n[1]/max(.1,T['log',s]); print(f"  = own and group: ours {ro:.2f}/m logs {rl:.2f}/m"+(f' = {ro/rl:.2f}' if rl else ''))
