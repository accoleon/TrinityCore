"""Before/after by ability for one spec: gather G, window from the stand; plus creatures hit, tank distance, uptime. args spec G secs before after"""
import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import defaultdict
import statistics as S
spec,G,secs=A[0],int(A[1]),float(A[2]); sp=m.Spells({}); T=[defaultdict(lambda:[0,0,0.0]),defaultdict(lambda:[0,0,0.0])]; N=[0,0]; X=[defaultdict(list),defaultdict(list)]
for i in(0,1):
  for db in A[3+i].split(','):
    o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
    for P in o.parties(24):
        g=[k for k,v in P.members.items() if v['spec']==spec][0]
        ch=[x for _,x in P.chains().items() if x['stand'] and x['pack']>=8]
        if len(ch)<G: continue
        lo=ch[G-1]['stand']; hi=lo+secs*1000; N[i]+=1; per=defaultdict(set); al=set()
        X[i]['pack'].append(ch[G-1]['pack']); X[i]['stand s'].append((lo-P.start)/1000)
        for t,s,am,fl,src,tg in o.q('select t,spell,amount+absorbed,flags,source,target from damage_done where guid=? and run_id=? and t between ? and ? and target is not null',g,P.run,lo,hi):
            k=('pet ' if src else '')+sp.name(s or 1); x=T[i][k]; x[0]+=1; x[1]+=bool(fl&2); x[2]+=am or 0; per[int((t-lo)//1000)].add(tg); al.add(tg)
        X[i]['distinct targets hit'].append(len(al)); X[i]['seconds with a hit'].append(len(per)); X[i]['targets per active s'].append(S.mean([len(v) for v in per.values()]) if per else 0)
        first=min(per) if per else 99; X[i]['first hit s'].append(first)
        X[i]['party M'].append(sum(x or 0 for x, in o.q('select amount+absorbed from damage_done where run_id=? and t between ? and ? and target is not null and guid in (%s)'%','.join(map(str,P.members)),P.run,lo,hi))/1e6)
print(spec,'gather',G,secs,'n',N)
for k in X[0]: print(f'{k:24s}',round(S.mean(X[0][k]),1),round(S.mean(X[1][k]),1),[round(v) for v in X[0][k]][:8],[round(v) for v in X[1][k]])
for k in sorted(set(T[0])|set(T[1]),key=lambda k:-abs(T[0][k][2]/N[0]-T[1][k][2]/N[1]))[:14]:
    a,b=T[0][k],T[1][k]; print(f'{k:28s} M {a[2]/N[0]/1e6:6.2f} {b[2]/N[1]/1e6:6.2f}  hits {a[0]/N[0]:6.1f} {b[0]/N[1]:6.1f}  per hit k {a[2]/max(1,a[0])/1e3:6.1f} {b[2]/max(1,b[0])/1e3:6.1f}  crit {100*a[1]/max(1,a[0]):.0f} {100*b[1]/max(1,b[0]):.0f}')
