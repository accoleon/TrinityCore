"""Each second an Earthwhisper Tender is over 12 yd from the tank: the guard order on it, how far its holder is, the phase, the kick rows."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
Q=[r for r in pickle.load(open('/tmp/gu/dist.pkl','rb')) if r['e']==241814]; A=C.Counter(); B=C.Counter(); det=[]
for n in PARTIES:
    o=load(n); pl={g:[(t,x,y) for t,gg,k,x,y,p in o.ev if gg==g and x] for g in o.names}; ti={g:[a[0] for a in v] for g,v in pl.items()}
    dd=C.defaultdict(list); ords=C.defaultdict(list); un=C.defaultdict(list); ch=[]
    for t,g,k,x,y,p in o.ev:
        if k=='death/died': dd[g].append((t,0))
        elif k=='death/revived': dd[g].append((t,1))
        elif k=='controller/order' and p.get('role')=='guard': ords[p['target_guid']].append((t,g,p['order_id'],p['state'],p['reason']))
        elif k=='controller/kick_unassigned': un[p['caster_guid']].append((t,p['why']))
        elif k=='pull/chain': ch.append((t,p))
    def at(g,t):
        i=bisect.bisect(ti[g],t); c=[pl[g][j] for j in(i-1,i) if 0<=j<len(pl[g]) and abs(pl[g][j][0]-t)<4]; return min(c,key=lambda a:abs(a[0]-t)) if c else None
    def alive(g,t):
        a=[z for z in dd[g] if z[0]<t]; return not a or a[-1][1]
    for r in Q:
        if r['p']!=n: continue
        low=int(r['g'].rsplit('-',1)[1],16); L=[]
        for s,a in enumerate(r['ser']):
            if not a or a[0]<=12: continue
            t=r['first']+s; op=None
            for z in ords[low]:
                if z[0]>t: break
                if z[3] in('issued','accepted'): op=z
                elif op and op[2]==z[2]: op=(z[0],None,z[2],z[3],z[4])
            last=[c for c in ch if c[0]<=t]; res=[c[1]['result'] for c in last]; begin=max([c[0] for c in last if c[1]['result']=='begin'],default=None); stand=max([c[0] for c in last if c[1]['result']=='stand'],default=None)
            phase='no gather' if begin is None else 'gathering' if stand is None or stand<begin else 'stand' if t-stand<90 else 'later'
            living=[g for g in o.names if g!=o.tank and alive(g,t)]; M={g:at(g,t) for g in living}; md={g:math.hypot(m[1]-a[1],m[2]-a[2]) for g,m in M.items() if m}
            st_='no order' if not op or not op[1] and op[4]=='' else ('ended: '+str(op[4])) if not op[1] else 'held, dead' if not alive(op[1],t) else 'held, %s'%('?' if op[1] not in md else 'at it' if md[op[1]]<=8 else 'within 30' if md[op[1]]<=30 else 'beyond 30')
            b='before' if t<r['fd'] else 'after'
            A[(b,phase,st_)]+=1; B[(b,'nearest dealer', '<=8' if md and min(md.values())<=8 else '<=30' if md and min(md.values())<=30 else '>30')]+=1
            L.append((s,round(a[0]),phase,st_,{o.names[g][:4]:round(v) for g,v in md.items()}))
        if len(L)>=10: det.append((n,low,round(r['first']),b,L))
for k,v in sorted(A.items(),key=lambda z:(z[0][0]!='before',-z[1])): print(v,k)
print(); [print(v,k) for k,v in sorted(B.items())]
for d in det:
    print(d[:4]); 
    for l in d[4][::4]: print('   ',*l)
