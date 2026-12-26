"""walkable.py SET...: every hold off the tank with moments (half seconds) in which the healer is free, Blessing of Freedom ready, the ring's ticks (1309964, 1.2 s) are on one of the two only and a running Pulverize lands 2.6 to 10 s later:
yards between the two, seconds to the landing, how long the hold lasted before and after, the healer's walk, orders and health."""
import sys,math
from ev import *
from sec import at
def holds(S,g):
    out=[];cur=None
    for x in S['ev']:
        if x[1]==g and x[3]=='hazard':
            if x[4].get('what')=='root_held' and cur is None: cur=x[0]
            elif x[4].get('what')=='root_ended' and cur is not None: out.append((cur,x[0]));cur=None
    return out+([(cur,next((t for t,q in S['dead'] if q==g and t>cur),cur+8))] if cur is not None else [])
for d in sys.argv[1:]:
    n=0
    for S in base.keys(d):
        h=S['healer'];fr=[x[0] for x in S['ev'] if x[1]==h and x[3]=='root_free' and x[4]['spell']==1044 and x[4]['cast_result']==0];hh=holds(S,h);P=[p+4 for p in casts(S,1240280)]
        for g,m in S['members'].items():
            if g in(h,S['tank']): continue
            for a,b in holds(S,g):
                L=[]
                for i in range(int((b-a)*2)+1):
                    t=a+i/2;l=next((l for l in P if 2.6<=l-t<=10),None)
                    if l is None or any(x<=t<y for x,y in hh) or any(t-25<u<=t for u in fr): continue
                    s=lambda u:any(r[1]==u and r[4]==1309964 and abs(r[0]-t)<=1.2 for r in S['taken'])
                    if s(g)!=s(h): L.append((t,l,s(h)))
                if not L: continue
                n+=1;t,l,i=L[0];p,q=at(S,g,t),at(S,h,t);hp=[v for v in S['pos'][h] if v[0]<=t]
                hit=any(r[1]==g and r[4]==1240280 and abs(r[0]-l)<1 for r in S['taken'])
                print(d+S['label'],round(t,1),m[1],'%.0f yd'%math.dist(p,q) if p and q else '?','landing in %.1f'%(l-t),'moments',len(L),'held %.1f s before, %.1f after'%(t-a,b-t),'healer','inside' if i else 'outside','%.0f%%'%(100*hp[-1][3]/hp[-1][4]) if hp else '','Freedom next %s'%[round(u-t,1) for u in fr if u>=t][:1],'last %s'%[round(u-t,1) for u in fr if u<t][-1:],'HIT' if hit else 'not hit',
                    [(round(x[0]-t,1),x[3],x[4].get('what') or x[4].get('via') or x[4].get('owner') or x[4].get('name')) for x in S['ev'] if x[1]==h and t-1.5<=x[0]<=t+2 and x[2] in('controller','avoid','shelter','owner','spacing') and x[4].get('what')!='party_sight'][:7])
    print(d,'holds with such a moment',n)
