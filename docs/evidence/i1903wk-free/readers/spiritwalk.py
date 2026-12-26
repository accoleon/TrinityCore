"""spiritwalk.py SET...: every hold of an Elemental Shaman by a Glacial Tomb: whether Spirit Walk was ready as it began, else what spent it, how long before, and whether the Avatar fought then."""
import sys
from ev import *
n=ready=0;why=C.Counter();allu=C.Counter()
for d in sys.argv[1:]:
    for S in base.keys(d):
        g=next((g for g,m in S['members'].items() if str(m[1])=='262'),None)
        if g is None: continue
        av=[r[0] for r in S['dealt'] if r[3]==241869];a0=min(av) if av else 1e9
        use=sorted((x[0],x[4].get('why') or x[3],x[4].get('yd') or x[4].get('gap_yd') or x[4].get('walk_yd')) for x in S['ev'] if x[1]==g and x[3] in('move_ability','root_free') and x[4].get('spell')==58875 and (x[4].get('cast_result') in(0,None)))
        for t,w,y in use: allu[(w,'Avatar fights' if a0<=t<=max(av) else 'before' if t<a0 else 'after')]+=1
        h=[x[0] for x in S['ev'] if x[1]==g and x[3]=='hazard' and x[4].get('what')=='root_held'];st_=[]
        for t in h:
            if not st_ or t-st_[-1][1]>3: st_.append([t,t])
            st_[-1][1]=t
        for t,e in st_:
            n+=1;p=[u for u in use if u[0]<t-.3 and u[0]>t-60]
            if not p: ready+=1;continue
            u=p[-1];why[(u[1],'Avatar fights' if a0<=u[0] else 'before the Avatar by %d-%d s'%(10*int((a0-u[0])/10),10*int((a0-u[0])/10)+10))]+=1
print('holds',n,'ready',ready,'%.0f%%'%(100*ready/max(1,n)));print('spent by',why.most_common());print('uses',allu.most_common())
