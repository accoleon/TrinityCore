# blood: what the party does between the end of the second gather and the boss: tank walk, stand reasons, first blows
from lib import *; import json
from mix import ourev,refev
for i,P in enumerate(ours(J+'rh.sqlite','blood')):
    e=sorted(ourev(P,560)); s=C.Counter()
    for t,_,a,*_r in e: s[int(t)]+=a
    def quiet(lo,hi):
        out=[];run=None
        for x in range(lo,hi):
            if s[x]<2e5:
                run=run if run is not None else x
            else:
                if run is not None and x-run>=5: out.append((run,x-run))
                run=None
        if run is not None: out.append((run,hi-run))
        return out
    q=quiet(60,560)
    why=[(round((t-P.st)/1000),json.loads(p)) for t,p in P.d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='stand_reason' and t between ? and ? order by t",(P.run,P.inst,P.st+60000,P.st+560000))]
    def reasons(a,n):
        c=C.Counter()
        for (t,d),(u,_) in zip(why,why[1:]):
            o=min(u,a+n)-max(t,a)
            if o>0: c[d['reason']]+=o
        return dict(c.most_common(4))
    print(i,'quiet %d s:'%sum(n for _,n in q),'; '.join(f'{a}+{n} {reasons(a,n)}' for a,n in q))
s=C.Counter()
for t,_,a,*_r in refev('blood'): s[int(t)]+=a
print('log quiet',[x for x in range(60,560) if s[x]<2e5])
