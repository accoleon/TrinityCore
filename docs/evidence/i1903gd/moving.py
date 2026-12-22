"""moving.py: share of time the healer moves (speed over 1 s above 2 yd/s), casts a minute while moving by group, and seconds moving with no cast. Reads sides.pkl"""
import os, pickle, collections, bisect, math, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import where, need_lib as nl
R=where.R
T=collections.defaultdict(collections.Counter)
for r in R:
    al=where.alive(r); hd=where.hdead(r) if r['side']=='ours' else 1e9; k=r['label'] if r['side']=='ref' else 'ours'; ps=r['pos']; ts=[p[0] for p in ps]
    def sp(t):
        i=bisect.bisect_right(ts,t-.6)-1; j=bisect.bisect_left(ts,t+.6)
        if i<0 or j>=len(ps) or ps[j][0]-ps[i][0]>3: return None
        return math.hypot(ps[j][1]-ps[i][1],ps[j][2]-ps[i][2])/(ps[j][0]-ps[i][0])
    oc=nl.occ(r)
    for s in range(int(min(r['end'],hd))):
        p=where.place(r,al,s)
        if not p: continue
        v=sp(s+.5); m='?' if v is None else 'mov' if v>2 else 'still'
        T[k,p][m,'sec']+=1; T[k,p][m,'free']+=1-sum(oc[s*10:s*10+10])/10
    for t,s in r['casts']:
        p=where.place(r,al,t)
        if not p or t>=hd or s in nl.OFF: continue
        v=sp(t); m='?' if v is None else 'mov' if v>2 else 'still'; T[k,p][m,nl.grp(s)]+=1; T[k,p][m,s]+=1
for p in ('The Hoardmonger','Sentinel of Winter','Nalorakk','trash 10-99','trash 5-9','trash 2-4','trash 1-1'):
    print('##',p,'moving share | while moving: free share, casts/min damage heal totem | standing: the same')
    for k in ('+24','+25','+25b','+25c','+22','+19','+18','+17','ours'):
        c=T.get((k,p))
        if not c: continue
        n=sum(c[m,'sec'] for m in('mov','still','?')); f=lambda m:f"{100*c[m,'free']/max(1,c[m,'sec']):3.0f}% "+' '.join(f"{60*c[m,g]/max(1,c[m,'sec']):4.1f}" for g in('damage','heal','totem'))+f" LvB {60*c[m,51505]/max(1,c[m,'sec']):.1f} FS {60*c[m,470411]/max(1,c[m,'sec']):.1f}"
        print(f"{k:5s} mov {100*c['mov','sec']/n:3.0f}% unknown {100*c['?','sec']/n:3.0f}% | {f('mov')} | {f('still')}")
