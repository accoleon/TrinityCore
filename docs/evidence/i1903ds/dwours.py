"""Ours: same-instant non-crit Rip/Rake/Frantic Frenzy ticks on enemies with the druid's Dreadful Wound over ones without it."""
import sqlite3,sys,json,statistics as st,bisect
from collections import defaultdict,Counter
c=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2])
E=defaultdict(list)
for n,t,p in c.execute("select name,t,payload from e where run_id=? and feature='damage' and type='done'",(run,)):
    p=json.loads(p)
    if p['spell'] in (441812,1079,155722,405233,1244079) and p.get('kind')=='periodic': E[n].append((t,p))
for sp in (1079,155722,405233,1244079):
    r=[]
    for n,ev in E.items():
        dw=defaultdict(list)
        for t,p in ev:
            if p['spell']==441812: dw[p['target_guid']].append(t)
        g=defaultdict(lambda:([],[]))
        for t,p in ev:
            if p['spell']!=sp or p['crit']: continue
            L=dw[p['target_guid']]; i=bisect.bisect_left(L,t)
            has=0<i<len(L) and L[i]-t<=2050 and t-L[i-1]<=2050
            no=(i>=len(L) or L[i]-t>4000) and (i==0 or t-L[i-1]>4000)
            if has or no: g[(t//100,p['target_entry'])][0 if has else 1].append(p['amount'])
        for a,b in g.values():
            if a and b: r.append(st.median(a)/st.median(b))
    if r: print(sp,len(r),'median',round(st.median(r),3),Counter(round(x,2) for x in r).most_common(6))
