"""orders.py: during an Avatar's life, seconds each damage dealer's target was each creature, by why it was taken; focus orders by entry"""
import sys,re,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
F=C.Counter();Sec=C.defaultdict(C.Counter);n=0
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    T=C.defaultdict(list)
    for e in P['ev']:
        if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry')==241869: T[e[4].get('target_guid')].append(e[0])
    av=[(min(t),max(t)) for t in T.values()]
    inn=lambda t: any(a<=t<=b for a,b in av)
    cur={}
    for e in P['ev']:
        if e[2]=='controller' and e[3]=='order' and e[4].get('kind')=='target' and e[4].get('state')=='issued' and inn(e[0]):
            F[(e[4].get('role'),e[4].get('target') or e[4].get('name'),e[4].get('why') or e[4].get('detail') )]+=1
            if n<2: n+=1; print(e[4])
        if e[2]=='target' and e[3]=='assist' and e[4].get('what')=='attack':
            m=P['mem'][e[1]][:4]
            if m in cur and inn(cur[m][0]): Sec[m][cur[m][1:]]+=min(e[0]-cur[m][0],30)
            cur[m]=(e[0],e[4].get('target'),re.sub(r'\d+','N',str(e[4].get('reason')))[:34])
for k,v in F.most_common(20): print(v,k)
for m in('Arms','Elem','Subt'):
    s=sum(Sec[m].values()); print(m,round(s),[(k,round(v/s,2)) for k,v in Sec[m].most_common(11)])
