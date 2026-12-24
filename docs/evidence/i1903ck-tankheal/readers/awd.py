"""Distance of the nearest creature at each Avenging Wrath and seconds until the first Shield of the Righteous."""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
import math, statistics as S
D=[]
for db in A:
    o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
    cols=[c[1] for c in o.q("pragma table_info(creature_sample)")]
    if db==A[0]: print(cols)
    for P in o.parties(24):
        g=[k for k,v in P.members.items() if v['spec']=='Paladin-Holy'][0]
        c=[(t,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last))]
        for n,w in enumerate([t for t,s in c if s==31884]):
            p=o.q('select x,y,hp,max_hp from member_sample where guid=? and run_id=? and t between ? and ? order by abs(t-?) limit 1',g,P.run,w-1000,w+1000,w)
            low=[100*h/x for h,x in o.q('select hp,max_hp from member_sample where run_id=? and t between ? and ? and max_hp>0 and hp>0',P.run,w-400,w+400)]
            cr=o.q('select x,y from creature_sample where run_id=? and t between ? and ?',P.run,w-600,w+600)
            if not p or not cr: continue
            d=min(math.dist(p[0][:2],q) for q in cr)
            sr=min([t-w for t,s in c if s==415091 and t>=w] or [99999])/1000
            D.append((n+1,d,sr,min(low) if low else -1))
for n in range(1,8):
    x=[d for d in D if d[0]==n]
    if x: print('AW',n,'n',len(x),'nearest',sorted(round(d[1]/100,1) for d in x)); print('    first SotR s, near<=8:',sorted(round(d[2]) for d in x if d[1]<=800),' farther:',sorted(round(d[2]) for d in x if d[1]>800))
