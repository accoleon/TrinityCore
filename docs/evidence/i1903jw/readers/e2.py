"""e2.py PKL..: per Effigy of the stand: seconds each dealer held an order on it; its damage a second from members with an order on it and from the others (its area damage), the same second's median damage on another creature of the stack (not the Spirit)"""
import sys; sys.path.insert(0,'rd')
from common import *
gid=lambda k:int(k.split('-')[-1],16) if isinstance(k,str) else int(k)
AO=[];AR=[];OD=C.defaultdict(list);NO=C.defaultdict(list);tot=[];AW=[]
for f in sys.argv[1:]:
    if f[0]=='-': continue
    for s,P in pickle.load(open(f,'rb')).items():
        iv=C.defaultdict(list); op={}
        for t,m,k,d in P['other']:
            if k!='controller.order' or d.get('kind')!='target': continue
            g=gid(d.get('target_guid') or 0); key=(m,d['order_id'])
            if d['state']=='accepted' and d['target_entry']==EFFIGY: op[key]=(t,g)
            elif d['state'] in('landed','missed','refused','cancelled','expired','replaced','done') and key in op:
                a,g=op.pop(key); iv[g].append((m,a,t))
        for (m,_),(a,g) in op.items(): iv[g].append((m,a,a+20))
        D=C.defaultdict(list)
        for x in P['done']: D[gid(x[5])].append(x)
        ent={g:v[0][4] for g,v in D.items()}
        for g,v in D.items():
            if ent[g]!=EFFIGY: continue
            b=v[0][0]; k=[x[0] for x in v if x[6]]
            if not -8<=b<=90: continue
            e=k[0] if k else v[-1][0]
            L=e-b
            if L<1.5: continue
            on=C.Counter()
            for m,a,z in iv.get(g,[]): on[m]+=max(0,min(z,e)-max(a,b))
            dmo=C.Counter(); dmn=C.Counter()
            for x in v:
                (dmo if any(m==x[1] and a<=x[0]<=z+.2 for m,a,z in iv.get(g,[])) else dmn)[x[1]]+=x[3]
            others=[sum(x[3] for x in w if b<=x[0]<=e)/L for h,w in D.items() if h!=g and ent[h] not in(SPIRIT,EFFIGY) and sum(b<=x[0]<=e for x in w)>=3 and max(x[0] for x in w)>=e-1]
            area=sum(dmn.values())/L
            for m in on:
                if on[m]>1.5: OD[m].append(dmo[m]/on[m])
            for m in ('Outlaw','Feral','Arms','tank'):
                if L-on[m]>3: NO[m].append(dmn[m]/(L-on[m]))
            tot.append(sum(on.values())); AO.append(area); AR.append(med(others) or 0)
            if '-v' in sys.argv: print(s,g,f'{b:.1f} life {L:.1f}','on it s',{m:round(q,1) for m,q in on.items()},f'not ordered {area/1e3:.0f}k/s, stack creature {(med(others) or 0)/1e3:.0f}k/s n {len(others)}')
print('Effigies',len(tot),'ordered dealer seconds',round(sum(tot)),'median each',round(med(tot),1),'| damage/s on it from members without an order',round(med(AO)/1e3),'k; on a creature of the stack',round(med(AR)/1e3),'k')
print(' a member with an order on it, k/s',{m:(round(med(v)/1e3),len(v)) for m,v in OD.items()},' without',{m:(round(med(v)/1e3),len(v)) for m,v in NO.items()})
