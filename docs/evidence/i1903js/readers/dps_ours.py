"""dps_ours.py DIR DB:RUN SUFFIX..: each party's first Nanea fight, the same table; seconds alive; seconds with no strike, out of melee reach"""
import sys,math
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
import json as J
for s in sys.argv[2:]:
    P=party(s)
    if not P: continue
    P['end']+=300e3 if not P['na'] else 0; R=rows(P,['damage','death'])
    z=[t for t,m,f,ty,d,x,y in R if f=='damage' and d.get('target_entry')==244889 and ty in('done','white')]
    if not z: continue
    a=z[0]; b=a
    for t in z:
        if t-b>25: break
        b=t
    T=C.defaultdict(C.Counter); act=C.defaultdict(set); dead=C.defaultdict(float); dt={}
    for t,m,f,ty,d,x,y in R:
        if f=='death' and ty=='died' and a<=t<=b: dt[m]=t
        if f=='death' and ty=='revived' and m in dt: dead[m]+=t-dt.pop(m)
        if f=='damage' and a<=t<=b and d.get('target_entry') and ty=='done': T[m][NM.get(d['target_entry'],d['target_entry'])]+=d['amount']; act[m].add(int(t))
    for m,t in dt.items(): dead[m]+=b-t
    print(f"{s} +{P['lv']} {a:.0f}-{b:.0f} {b-a:.0f} s party {sum(sum(v.values()) for v in T.values())/(b-a)/1e3:.0f}k/s | "+' | '.join(f"{m} {sum(v.values())/max(1,b-a-dead[m])/1e3:.0f} alive {b-a-dead[m]:.0f} s idle {b-a-dead[m]-len(act[m]):.0f} "+','.join(f'{k}:{x/1e6:.1f}' for k,x in v.most_common(4)) for m,v in sorted(T.items())))
