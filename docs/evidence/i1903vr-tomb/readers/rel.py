"""rel.py SET...: held members within the strike by the seconds before Pulverize lands: how the hold ended (own cast, another's cast, the tomb broken) and when; for a
rule that spends an immunity at x seconds, how many holds would still end by themselves in time to walk out (2.3 s) and how many not; the class of the held."""
import sys
from ev import *
from pair import pairs
R=[]
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            for g,m in S['members'].items():
                if g==S['tank']: continue
                e=[x for x in S['ev'] if x[1]==g and x[3]=='hazard' and x[4].get('what') in('root_held','root_ended') and w-4<=x[0]<=land+4]
                h=next((x[0] for x in e if x[4]['what']=='root_held'),None)
                if h is None: continue
                z=next((x[0] for x in e if x[4]['what']=='root_ended' and x[0]>=h),None)
                f=[x for x in S['ev'] if x[3]=='root_free' and h-1<=x[0]<=land and (x[1]==g or x[4].get('target_guid')==g)]
                hit=any(r[4]==1240280 and r[1]==g and abs(r[0]-land)<1 for r in S['taken'])
                R.append((d+S['label'],round(land),m[1],round(land-h,1),round(land-z,1) if z else -9,f[0][4]['name'] if f else '',hit))
print('holds',len(R),'hit',sum(r[6] for r in R))
for sp in(None,261):
    X=[r for r in R if sp is None or r[2]==sp];print('spec',sp or 'all',len(X),'ended by',C.Counter(r[5] or 'broken' for r in X))
    B=[r for r in X if not r[5]]
    for x in(6,5.5,5,4.5,4,3.5,3.2,3,2.7,2.5): 
        q=[r for r in B if r[3]>=x and r[4]<x];print('  at',x,'s still held',len(q),'of',len(B),'| ends by itself before 2.3 s',sum(r[4]>=2.3 for r in q),'later',sum(r[4]<2.3 for r in q),'of these hit',sum(r[6] for r in q if r[4]<2.3))
for r in R:
    if r[2]==261: print(r)
