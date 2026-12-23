from plib import *
k,t0,t1=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]);P=PR[k]
for t,c in P['chain']:
    if t0<=t<=t1: print(f"{(t-t0)/1000:6.1f} CH {str({a:(round(b,1) if isinstance(b,float) else b) for a,b in c.items() if a not in('group','instance_id')})[:330]}")
last=0
for r in P['sp']:
    if t0<=r[0]<=t1 and r[0]-last>=950:
        last=r[0]
        q=[]
        for s in('Rogue-Subtlety','Warrior-Arms','Shaman-Elemental','Paladin-Holy'):
            m=P['m'][s];p=pos(m,r[0]);o=order(m,r[0]);w=owner(m,r[0]);i=bisect.bisect_right(m['aT'],r[0])-1;a=m['a'][i][1] if i>=0 else {}
            q.append(f"{s[0]}:{d2(*p,r[4],r[5]) if p else -1:.0f}({(p or (0,0))[0]:.0f},{(p or (0,0))[1]:.0f}) {(o[1]['role'][:3]+' '+o[1]['target'][:8]) if o else '-'} {w[1][:12] if w else ''} {a.get('target','')[:8] if a.get('what')=='attack' else 'x'}")
        f=lambda x,y:sum(d2(x,y,u[1],u[2])<=8.5 for u in r[7])
        print(f"{(r[0]-t0)/1000:6.1f} s{r[1]:.0f} tank ({r[4]:.0f},{r[5]:.0f}) n{len(r[7])} at tank {f(r[4],r[5])} {r[3]} | "+' | '.join(q))
