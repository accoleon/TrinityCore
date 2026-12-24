"""Rune Mastery: chance per cast that spends a Rune while the buff does not stand (a refresh writes no row)."""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import Counter
import bisect
R={206930,433895,43265,195292,195182}; sp=m.Spells({})
for grp in A:
    n=Counter();h=Counter();free=Counter()
    for db in grp.split(','):
        o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
        for P in o.parties(24):
            g=[k for k,v in P.members.items() if 'Blood' in v['spec']][0]
            ev=o.q('select t,what from member_aura where guid=? and run_id=? and spell=374585 and t>=? order by id',g,P.run,P.start); T=[t for t,_ in ev]
            cc=o.q('select t,what from member_aura where guid=? and run_id=? and spell=81141 and t>=? order by id',g,P.run,P.start); C=[t for t,_ in cc]
            for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last)):
                if s not in R: continue
                i=bisect.bisect_left(T,t-150)-1
                if i>=0 and ev[i][1]!=2: continue
                n[s]+=1; h[s]+=any(-150<=x-t<=400 and w!=2 for x,w in ev[max(0,i):i+4])
                j=bisect.bisect_left(C,t-50)-1; free[s]+= s==43265 and j>=0 and cc[j][1]!=2
    print(grp,{sp.name(s):(n[s],round(h[s]/n[s],3)) for s in n},'all %.3f'%(sum(h.values())/sum(n.values())),'free Death and Decay',free[43265])
