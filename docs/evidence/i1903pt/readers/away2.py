# escort orders: the caster's distance at the start (its cast rows), the seconds until the member is back within 10 yd of the tank or the order ends
from plib import *
R=C.defaultdict(list)
for k,P in PR.items():
    for s in AR:
        m=P['m'][s];op={}
        for t,o in m['o']:
            if o['role']!='escort': continue
            i=o['order_id']
            if o['state'] in('issued','accepted','fired'): op.setdefault(i,(t,o))
            elif i in op:
                t0,o0=op.pop(i);a=spat(P,t0,1500);b=spat(P,t,1500);p=pos(m,t0)
                if not a or not p or len(a[7])<8: continue
                c=[u for u in a[7] if u[0]==o0['target_entry']]
                if not c: continue
                q=max(c,key=lambda u:d2(u[1],u[2],a[4],a[5]))
                R[s].append((d2(q[1],q[2],a[4],a[5]),d2(*p,q[1],q[2]),(t-t0)/1000,o['state'],o.get('reason'),k,int(t0),len(a[7])))
for s,v in R.items():
    print(s,len(v),'caster to tank yd %.0f walk %.0f away s %.1f'%tuple(S.median(x[i] for x in v) for i in(0,1,2)))
    for lo,hi in((0,20),(20,35),(35,90)):
        w=[x for x in v if lo<=x[0]<hi]
        if w: print('   caster',lo,hi,len(w),'away median %.1f mean %.1f'%(S.median(x[2] for x in w),S.mean(x[2] for x in w)),C.Counter((x[3],x[4]) for x in w).most_common(4))
